#!/usr/bin/env python3
"""Review the exact five native TLS fixture scenarios; not device evidence."""
import argparse
import json
import re
from pathlib import Path

MAX_BYTES = 4 * 1024 * 1024
EXPECTED = {
    "valid": ("admitted", "valid", 1, 31),
    "alternate": ("denied", "valid", 1, 31),
    "cancel": ("denied", "valid", 1, 27),
    "deadline": ("denied", "valid", 0, 27),
    "rollback": ("denied", "invalid", 0, 27),
}
TAG = "TLS fixture session:"
RECORD = re.compile(
    TAG + r" case=(valid|alternate|cancel|deadline|rollback)"
    r" outcome=(admitted|denied) timing=(valid|invalid) budget=([01])"
    r" attempted=([0-9]{1,2}) available=([0-9]{1,2}) source=synthetic"
    r"(?: setup=([0-9]{1,12}) connect=([0-9]{1,12})"
    r" handshake=([0-9]{1,12}) cleanup=([0-9]{1,12})"
    r" total=([0-9]{1,12}))?"
)


def valid_record(match):
    """Check outcome, coverage, timing validity and exact budget semantics."""
    case, outcome, timing, budget, attempted, available, *phases = match.groups()
    budget, attempted, available = map(int, (budget, attempted, available))
    if (outcome, timing, budget, attempted) != EXPECTED[case]:
        return False
    if available != attempted:
        return False
    if timing == "invalid":
        return all(value is None for value in phases)
    if any(value is None for value in phases):
        return False
    values = tuple(map(int, phases))
    return sum(values[:-1]) == values[-1] and budget == (values[-1] < 10000)


def review(text):
    """Require one valid record per expected case, never echo raw input."""
    seen = set()
    errors = duplicates = 0
    for line in text.splitlines():
        if TAG not in line:
            continue
        match = RECORD.fullmatch(line)
        if not match or not valid_record(match):
            errors += 1
            continue
        case = match[1]
        if case in seen:
            duplicates += 1
        seen.add(case)
    passed = seen == set(EXPECTED) and not errors and not duplicates
    return {"valid_cases": len(seen), "expected_cases": len(EXPECTED),
            "invalid_records": errors, "duplicate_records": duplicates,
            "native_session_review_passed": passed,
            "resource_source": "synthetic", "physical_acceptance": False}


def main():
    """Read bounded private logs; report counts only."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    try:
        if args.log.is_symlink() or not args.log.is_file():
            raise ValueError
        with args.log.open("rb") as stream:
            data = stream.read(MAX_BYTES + 1)
        if not data or len(data) > MAX_BYTES:
            raise ValueError
        result = review(data.decode("utf-8"))
    except (OSError, ValueError):
        parser.exit(2, "TLS session review: invalid input\n")
    print(json.dumps(result, sort_keys=True))
    return 0 if result["native_session_review_passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
