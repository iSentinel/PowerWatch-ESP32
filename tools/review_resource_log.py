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


def summarize(text):
    """Return descriptive minima; never infer hardware acceptance."""
    minima = {}
    count = unavailable = malformed = regressions = 0
    previous = None
    max_capture = 0
    for line in text.splitlines():
        match = PREFIX.fullmatch(line)
        if not match:
            continue
        timestamp = int(match[1])
        if previous is not None and timestamp < previous:
            regressions += 1
        previous = timestamp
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
        max_capture = max(max_capture, values["capture_us"])
        for field in FIELDS[:-1]:
            minima[field] = min(minima.get(field, values[field]), values[field])
    return {
        "valid_samples": count,
        "unavailable_samples": unavailable,
        "malformed_samples": malformed,
        "timestamp_regressions": regressions,
        "minimum_observed": minima,
        "max_capture_us": max_capture if count else None,
        "physical_acceptance": False,
        "worker_stack_qualified": False,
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


def main():
    """Read a bounded local text file; no serial or network access."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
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
    print(json.dumps(report, sort_keys=True))
    return 0 if report["valid_samples"] and not (
        report["malformed_samples"] or report["timestamp_regressions"]
    ) else 1


if __name__ == "__main__":
    raise SystemExit(main())
