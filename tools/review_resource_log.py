#!/usr/bin/env python3
"""Summarize numeric ESP32 resource observations without echoing raw logs."""

import argparse
import json
import re
from pathlib import Path

FIELDS = (
    "internal_free", "internal_min", "internal_largest", "psram_free",
    "psram_largest", "main_stack_min", "capture_us",
)
PREFIX = re.compile(r"^[IW] \(([0-9]{1,12})\) pw_resources: (.*)$")
SAMPLE = re.compile(" ".join(f"{field}=([0-9]{{1,10}})" for field in FIELDS))
MAX_BYTES = 4 * 1024 * 1024
# ESP-IDF may wrap the entire log line in a severity color and reset.
COLOR_LINE = re.compile(r"^\x1b\[(?:0;)?(?:31|32|33|34|35|36|37)m(.*)\x1b\[0m$")
RESOURCE_TAG = re.compile(r"\bpw_resources:")
STACK_TAG = re.compile(r"\bpw_stack:")


def log_record(line):
    """Accept plain lines and complete known ANSI severity wrappers only."""
    match = COLOR_LINE.fullmatch(line)
    return match[1] if match else line

WORKER_SIZES = {"shelly": 8192, "telegram": 12288, "https": 8192}
STACK_PREFIX = re.compile(r"^[IW] \(([0-9]{1,12})\) pw_stack: (.*)$")
STACK_RECORD = re.compile(
    r"worker=(shelly|telegram|https) "
    r"(?:sample unavailable|stack_min=([0-9]{1,10}) configured=([0-9]{1,10}))"
)


def summarize_stacks(text):
    """Report separate task streams, including workers never observed."""
    workers = {
        name: {"configured_bytes": size, "valid_samples": 0,
               "unavailable_samples": 0, "zero_samples": 0,
               "min_free_bytes": None, "timestamp_regressions": 0,
               "malformed_samples": 0, "distinct_timestamps": 0,
               "valid_span_ms": None, "max_valid_gap_ms": None,
               "first_valid_ms": None, "last_valid_ms": None}
        for name, size in WORKER_SIZES.items()
    }
    previous = {}
    previous_payload = {}
    latest_valid = {}
    first_valid = {}
    malformed = 0
    for raw in text.splitlines():
        line = log_record(raw)
        match = STACK_PREFIX.fullmatch(line)
        if not match:
            if STACK_TAG.search(line):
                malformed += 1
            continue
        record = STACK_RECORD.fullmatch(match[2])
        if not record:
            malformed += 1
            continue
        name, free, configured = record.groups()
        item = workers[name]
        timestamp = int(match[1])
        if name in previous and timestamp < previous[name]:
            item["timestamp_regressions"] += 1
        if previous.get(name) == timestamp and previous_payload[name] != match[2]:
            item["malformed_samples"] += 1
            continue
        previous[name] = timestamp
        previous_payload[name] = match[2]
        if free is None:
            item["unavailable_samples"] += 1
        elif int(configured) != WORKER_SIZES[name] or int(free) > int(configured):
            item["malformed_samples"] += 1
        else:
            value = int(free)
            item["valid_samples"] += 1
            if name not in latest_valid or timestamp > latest_valid[name]:
                if name not in latest_valid:
                    first_valid[name] = timestamp
                else:
                    gap = timestamp - latest_valid[name]
                    old_gap = item["max_valid_gap_ms"]
                    item["max_valid_gap_ms"] = gap if old_gap is None else max(old_gap, gap)
                item["distinct_timestamps"] += 1
                latest_valid[name] = timestamp
                item["valid_span_ms"] = timestamp - first_valid[name]
                item["first_valid_ms"] = first_valid[name]
                item["last_valid_ms"] = timestamp
            item["zero_samples"] += value == 0
            minimum = item["min_free_bytes"]
            item["min_free_bytes"] = value if minimum is None else min(minimum, value)
    return {"workers": workers, "unattributed_malformed_samples": malformed}


def stack_errors(report):
    """Distinguish invalid observations from unobserved optional tasks."""
    return report["unattributed_malformed_samples"] or any(
        item["malformed_samples"] or item["timestamp_regressions"]
        or item["zero_samples"] for item in report["workers"].values()
    )


def summarize(text):
    """Return descriptive minima; never infer hardware acceptance."""
    minima = {}
    count = unavailable = malformed = regressions = 0
    zero_stack = 0
    previous = None
    previous_payload = None
    latest_valid = None
    first_valid = None
    max_gap = None
    distinct = 0
    max_capture = 0
    for raw in text.splitlines():
        line = log_record(raw)
        match = PREFIX.fullmatch(line)
        if not match:
            if RESOURCE_TAG.search(line):
                malformed += 1
            continue
        timestamp = int(match[1])
        if previous is not None and timestamp < previous:
            regressions += 1
        if previous == timestamp and previous_payload != match[2]:
            malformed += 1
            continue
        previous = timestamp
        previous_payload = match[2]
        if match[2] == "sample unavailable":
            unavailable += 1
            continue
        sample = SAMPLE.fullmatch(match[2])
        if not sample:
            malformed += 1
            continue
        values = dict(zip(FIELDS, map(int, sample.groups())))
        if not valid(values):
            malformed += 1
            continue
        count += 1
        zero_stack += values["main_stack_min"] == 0
        if latest_valid is None or timestamp > latest_valid:
            if latest_valid is None:
                first_valid = timestamp
            else:
                gap = timestamp - latest_valid
                max_gap = gap if max_gap is None else max(max_gap, gap)
            distinct += 1
            latest_valid = timestamp
        max_capture = max(max_capture, values["capture_us"])
        for field in FIELDS[:-1]:
            minima[field] = min(minima.get(field, values[field]), values[field])
    return {
        "valid_samples": count,
        "zero_main_stack_samples": zero_stack,
        "distinct_timestamps": distinct,
        "valid_span_ms": latest_valid - first_valid if distinct else None,
        "max_valid_gap_ms": max_gap,
        "first_valid_ms": first_valid,
        "last_valid_ms": latest_valid,
        "unavailable_samples": unavailable,
        "malformed_samples": malformed,
        "timestamp_regressions": regressions,
        "minimum_observed": minima,
        "max_capture_us": max_capture if count else None,
        "physical_acceptance": False,
        "worker_stack_qualified": False,
        "worker_stack": summarize_stacks(text),
    }


def valid(v):
    """Match the firmware's conservative numeric sample contract."""
    return (
        all(x <= 0xffffffff for x in v.values())
        and v["internal_min"] <= v["internal_free"]
        and v["internal_largest"] <= v["internal_free"]
        and v["psram_largest"] <= v["psram_free"]
        and v["capture_us"] <= 10000
    )


def worker_coverage(report, required, minimum):
    """Count distinct valid timestamps for explicitly selected workers."""
    return {
        name: {
            "required_distinct_samples": minimum,
            "observed_distinct_samples": report["workers"][name]["distinct_timestamps"],
            "sufficient": report["workers"][name]["distinct_timestamps"] >= minimum,
        }
        for name in sorted(set(required))
    }


def forbidden_worker_observations(report, forbidden):
    """Reject observed forbidden workers; silence is not proof of absence."""
    result = {}
    for name in sorted(set(forbidden)):
        item = report["workers"][name]
        observed = sum(item[key] for key in (
            "valid_samples", "unavailable_samples", "malformed_samples"))
        result[name] = {"observed_records": observed,
                        "sufficient": observed == 0}
    return result


def minimum_gate(observed, required):
    """Compare an observed minimum against an explicitly reviewed floor."""
    return {"required_bytes": required, "observed_bytes": observed,
            "sufficient": observed is not None and observed >= required}


def resource_floors(report, floors, worker_floors):
    """Do not substitute missing observations with zero or invented limits."""
    result = {name: minimum_gate(report["minimum_observed"].get(name), limit)
              for name, limit in floors.items()}
    for name, limit in worker_floors.items():
        observed = report["worker_stack"]["workers"][name]["min_free_bytes"]
        result[f"worker_{name}"] = minimum_gate(observed, limit)
    return result


def parse_floors(parser, args):
    """Require unique reviewed fields and positive bounded byte counts."""
    def collect(entries, allowed):
        result = {}
        for name, raw in entries:
            if (name not in allowed or name in result or
                    not re.fullmatch(r"[0-9]{1,10}", raw)):
                parser.error("invalid or duplicate memory floor")
            value = int(raw)
            if not 1 <= value <= allowed[name]:
                parser.error("memory floor outside valid byte range")
            result[name] = value
        return result
    floors = collect(args.minimum_memory, dict.fromkeys(FIELDS[:-1], 0xffffffff))
    workers = collect(args.minimum_worker_stack, WORKER_SIZES)
    if not set(workers).issubset(args.require_worker):
        parser.error("worker stack floor requires --require-worker")
    return floors, workers


def resource_window(report, minimum_span, maximum_gap):
    """Evaluate optional observed coverage, not physical acceptance."""
    span = report["valid_span_ms"]
    gap = report["max_valid_gap_ms"]
    return {
        "minimum_span_ms": minimum_span,
        "maximum_gap_ms": maximum_gap,
        "observed_span_ms": span,
        "observed_max_gap_ms": gap,
        "sufficient": (
            span is not None and span >= minimum_span
            and (maximum_gap is None or (gap is not None and gap <= maximum_gap))
        ),
    }


def shared_window(report, required, minimum):
    """Intersect valid observation endpoints, not continuous activity."""
    streams = [report] + [
        report["worker_stack"]["workers"][name]
        for name in sorted(set(required))
    ]
    start = end = span = None
    if all(item["first_valid_ms"] is not None for item in streams):
        start = max(item["first_valid_ms"] for item in streams)
        end = min(item["last_valid_ms"] for item in streams)
        if end >= start:
            span = end - start
        else:
            start = end = None
    return {
        "minimum_shared_span_ms": minimum,
        "observed_start_ms": start,
        "observed_end_ms": end,
        "observed_shared_span_ms": span,
        "sufficient": span is not None and span >= minimum,
    }


def main():
    """Read a bounded local text file; no serial or network access."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--require-worker", action="append",
                        choices=sorted(WORKER_SIZES), default=[])
    parser.add_argument("--forbid-worker", action="append",
                        choices=sorted(WORKER_SIZES), default=[],
                        help="Reject any observed record for this worker")
    parser.add_argument("--minimum-worker-samples", type=int, default=2,
                        help="Minimum distinct valid timestamps per required worker")

    parser.add_argument("--minimum-resource-samples", type=int, default=1,
                        help="Minimum distinct valid main-resource timestamps")

    parser.add_argument("--minimum-resource-span-ms", type=int, default=0,
                        help="Minimum span between valid resource observations")
    parser.add_argument("--maximum-resource-gap-ms", type=int,
                        help="Maximum gap between distinct valid observations")

    parser.add_argument("--minimum-worker-span-ms", type=int, default=0,
                        help="Minimum observed span per required worker")
    parser.add_argument("--maximum-worker-gap-ms", type=int,
                        help="Maximum valid observation gap per required worker")

    parser.add_argument("--minimum-shared-span-ms", type=int,
                        help="Minimum overlap of main and required worker windows")

    parser.add_argument("--minimum-memory", action="append", nargs=2,
                        metavar=("FIELD", "BYTES"), default=[],
                        help="Explicit minimum observed resource field in bytes")
    parser.add_argument("--minimum-worker-stack", action="append", nargs=2,
                        metavar=("WORKER", "BYTES"), default=[],
                        help="Explicit stack watermark floor for a required worker")
    args = parser.parse_args()
    floors, worker_floors = parse_floors(parser, args)
    if set(args.require_worker) & set(args.forbid_worker):
        parser.error("required and forbidden workers must be disjoint")
    if args.minimum_shared_span_ms is not None:
        if not 1 <= args.minimum_shared_span_ms <= 999999999999:
            parser.error("minimum shared span outside timestamp range")
        if not args.require_worker:
            parser.error("shared span requires --require-worker")
    if not 0 <= args.minimum_worker_span_ms <= 999999999999:
        parser.error("minimum worker span outside timestamp range")
    if (args.maximum_worker_gap_ms is not None
            and not 1 <= args.maximum_worker_gap_ms <= 999999999999):
        parser.error("maximum worker gap outside timestamp range")
    if (args.minimum_worker_span_ms or args.maximum_worker_gap_ms is not None) and not args.require_worker:
        parser.error("worker window requires --require-worker")
    if not 0 <= args.minimum_resource_span_ms <= 999999999999:
        parser.error("minimum resource span outside timestamp range")
    if (args.maximum_resource_gap_ms is not None
            and not 1 <= args.maximum_resource_gap_ms <= 999999999999):
        parser.error("maximum resource gap outside timestamp range")
    if not 1 <= args.minimum_resource_samples <= 10000:
        parser.error("minimum resource samples must be between 1 and 10000")
    if not 1 <= args.minimum_worker_samples <= 10000:
        parser.error("minimum worker samples must be between 1 and 10000")

    try:
        if not args.log.is_file() or args.log.is_symlink():
            raise ValueError("regular log required")
        with args.log.open("rb") as stream:
            data = stream.read(MAX_BYTES + 1)
        if len(data) > MAX_BYTES:
            raise ValueError("log too large")
        report = summarize(data.decode("utf-8", errors="replace"))
    except (OSError, ValueError):
        parser.exit(2, "Resource log unavailable or outside size limit\n")
    coverage = worker_coverage(report["worker_stack"], args.require_worker,
                               args.minimum_worker_samples)
    report["required_worker_coverage"] = coverage
    forbidden = forbidden_worker_observations(report["worker_stack"],
                                             args.forbid_worker)
    report["forbidden_worker_observations"] = forbidden
    report["required_resource_coverage"] = {
        "required_distinct_samples": args.minimum_resource_samples,
        "observed_distinct_samples": report["distinct_timestamps"],
        "sufficient": report["distinct_timestamps"] >= args.minimum_resource_samples,
    }
    report["required_resource_window"] = resource_window(
        report, args.minimum_resource_span_ms, args.maximum_resource_gap_ms)
    worker_windows = {
        name: resource_window(report["worker_stack"]["workers"][name],
                              args.minimum_worker_span_ms,
                              args.maximum_worker_gap_ms)
        for name in sorted(set(args.require_worker))
    }
    report["required_worker_windows"] = worker_windows
    shared = None
    if args.minimum_shared_span_ms is not None:
        shared = shared_window(report, args.require_worker, args.minimum_shared_span_ms)
    report["required_shared_window"] = shared
    memory = resource_floors(report, floors, worker_floors)
    report["required_memory_floors"] = memory
    print(json.dumps(report, sort_keys=True))
    return 0 if report["required_resource_coverage"]["sufficient"] and not (
        not report["required_resource_window"]["sufficient"]
        or report["malformed_samples"] or report["timestamp_regressions"]
        or report["zero_main_stack_samples"]
        or stack_errors(report["worker_stack"])
        or any(not item["sufficient"] for item in memory.values())
        or any(not item["sufficient"] for item in coverage.values())
        or any(not item["sufficient"] for item in forbidden.values())
        or any(not item["sufficient"] for item in worker_windows.values())
        or (shared is not None and not shared["sufficient"])
    ) else 1


if __name__ == "__main__":
    raise SystemExit(main())
