#!/usr/bin/env python3
"""Review numeric TLS fixture timing evidence, not physical acceptance."""
import argparse
import json
import re
from pathlib import Path

MAX_BYTES = 4 * 1024 * 1024
BUDGET = 10000
FIELDS = ("setup", "connect", "handshake_and_tls_release", "outer_cleanup", "total")
RECORD = re.compile(r"TLS timing ms: " + " ".join(
    f"{field}=([0-9]{{1,12}})" for field in FIELDS))


def review(text, expected, over_budget):
    """Require exactly the expected number of internally consistent observations."""
    valid = malformed = exceeded = 0
    maximum = None
    for line in text.splitlines():
        if "TLS timing ms:" not in line:
            continue
        match = RECORD.fullmatch(line)
        if not match:
            malformed += 1
            continue
        values = tuple(map(int, match.groups()))
        total = values[-1]
        if sum(values[:-1]) != total:
            malformed += 1
            continue
        valid += 1
        exceeded += total >= BUDGET
        maximum = total if maximum is None else max(maximum, total)
    passed = valid == expected and not malformed and exceeded == over_budget
    return {"valid_samples": valid, "malformed_samples": malformed,
            "budget_exceeded_samples": exceeded, "max_total_ms": maximum,
            "expected_samples": expected, "expected_budget_exceeded": over_budget,
            "timing_review_passed": passed, "physical_acceptance": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--expected-samples", type=int, required=True)
    parser.add_argument("--expected-budget-exceeded", type=int, required=True)
    args = parser.parse_args()
    if not 1 <= args.expected_samples <= 10000 or not (
            0 <= args.expected_budget_exceeded <= args.expected_samples):
        parser.error("invalid expected sample counts")
    try:
        if args.log.is_symlink() or not args.log.is_file():
            raise ValueError
        with args.log.open("rb") as stream:
            data = stream.read(MAX_BYTES + 1)
        if not data or len(data) > MAX_BYTES:
            raise ValueError
        result = review(data.decode("utf-8"), args.expected_samples,
                        args.expected_budget_exceeded)
    except (OSError, ValueError):
        parser.exit(2, "TLS timing review: invalid input\n")
    print(json.dumps(result, sort_keys=True))
    return 0 if result["timing_review_passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
