#!/usr/bin/env python3
"""Scan a private QA log for synthetic canaries without disclosing values."""

import argparse
import base64
import json
import re
from pathlib import Path
from urllib.parse import quote_from_bytes, quote_plus

MAX_LOG = 4 * 1024 * 1024
MAX_CANARIES = 4096
PERCENT = re.compile(rb"%[0-9a-fA-F]{2}")


def read_bounded(path, maximum):
    """Read only bounded regular non-symlink input."""
    if path.is_symlink() or not path.is_file():
        raise ValueError("regular input required")
    with path.open("rb") as stream:
        data = stream.read(maximum + 1)
    if len(data) > maximum or not data:
        raise ValueError("input size outside limit")
    return data


def parse_canaries(data):
    """Accept unique printable ASCII canaries, one per line."""
    values = data.splitlines()
    if not 1 <= len(values) <= 32 or len(set(values)) != len(values):
        raise ValueError("canary count or uniqueness invalid")
    if any(not 12 <= len(value) <= 128 or
           any(byte < 33 or byte > 126 for byte in value)
           for value in values):
        raise ValueError("canary format invalid")
    return values


def forms(value):
    """Enumerate finite raw, URL, JSON and base64 representations."""
    quoted = quote_from_bytes(value, safe="").encode()
    plus = quote_plus(value, safe="").encode()
    full = b"".join(b"%%%02X" % byte for byte in value)
    escaped = json.dumps(value.decode("ascii"))[1:-1].encode()
    slash = escaped.replace(b"/", b"\\/")
    standard = base64.b64encode(value)
    urlsafe = base64.urlsafe_b64encode(value)
    return {value, quoted, plus, full, escaped, slash,
            standard, standard.rstrip(b"="), urlsafe, urlsafe.rstrip(b"=")}


def inspect(log, canaries):
    """Count affected canaries, not matching bytes or positions."""
    normalized = PERCENT.sub(lambda match: match.group().upper(), log)
    hits = sum(any(form in log or
                   PERCENT.sub(lambda match: match.group().upper(), form)
                   in normalized for form in forms(value))
               for value in canaries)
    return {"checked_canaries": len(canaries), "matching_canaries": hits,
            "physical_acceptance": False, "complete_redaction_proven": False}


def main():
    """No raw values, locations, paths or exception details in output."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--canaries-file", type=Path, required=True)
    args = parser.parse_args()
    try:
        canaries = parse_canaries(read_bounded(args.canaries_file, MAX_CANARIES))
        report = inspect(read_bounded(args.log, MAX_LOG), canaries)
    except (OSError, ValueError):
        parser.exit(2, "Canary review: invalid or unavailable input\n")
    print(json.dumps(report, sort_keys=True))
    return int(report["matching_canaries"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
