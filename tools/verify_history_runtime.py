#!/usr/bin/env python3
"""Validate an extracted QA transcript; never attest target execution."""
import argparse
import pathlib
import re

MAX_BYTES = 4096
HEADER = "HISTORY_QA isolated memory fixture; no storage or network"
CASES = (("clean", 7), ("cancel", 2), ("corrupt", 3))
ROW = re.compile(
    r"HISTORY_QA case=(clean|cancel|corrupt) result=PASS "
    r"polls=([0-9]{1,3}) steps=([0-9]{1,2}) "
    r"stack_bytes=([0-9]{1,5}) elapsed_us=([0-9]{1,7}) "
    r"max_tick_ms=([0-9]{1,3})",
    re.ASCII,
)


def verify_case(line, expected_name, expected_steps):
    """Require the exact outcome and independently check resource gates."""
    match = ROW.fullmatch(line)
    if not match or match[1] != expected_name:
        raise ValueError(f"Invalid or unexpected case: {expected_name}")
    polls, steps, stack, elapsed, tick = map(int, match.groups()[1:])
    minimum_polls = expected_steps + (expected_name == "cancel")
    if steps != expected_steps or not minimum_polls <= polls <= 128:
        raise ValueError(f"Step/poll mismatch: {expected_name}")
    if not 2048 <= stack <= 8192:
        raise ValueError(f"Stack gate: {expected_name}")
    if not 0 <= elapsed < 2_000_000 or not 0 <= tick <= 50:
        raise ValueError(f"Timing gate: {expected_name}")
    # Millisecond timestamps are truncated independently.
    if tick * 1000 > elapsed + 999:
        raise ValueError(f"Inconsistent timing: {expected_name}")


def verify_transcript(raw):
    """Accept one complete, ordered, unadorned five-line transcript."""
    if not isinstance(raw, bytes) or not 0 < len(raw) <= MAX_BYTES:
        raise ValueError("Invalid transcript size")
    try:
        lines = raw.decode("ascii").replace("\r\n", "\n").split("\n")
    except UnicodeDecodeError as exc:
        raise ValueError("Non-ASCII transcript") from exc
    if len(lines) != 6 or lines[-1] != "" or lines[0] != HEADER:
        raise ValueError("Incomplete or ambiguous transcript")
    if lines[4] != "HISTORY_QA overall=PASS":
        raise ValueError("Overall result not PASS")
    for line, (name, steps) in zip(lines[1:4], CASES):
        verify_case(line, name, steps)


def main():
    """Bound file input and return a stable verdict without side effects."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("transcript", type=pathlib.Path)
    args = parser.parse_args()
    try:
        with args.transcript.open("rb") as stream:
            raw = stream.read(MAX_BYTES + 1)
        verify_transcript(raw)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"History transcript: FAIL: {exc}\n")
    print("History transcript: PASS (format/gates only; origin unverified)")


if __name__ == "__main__":
    main()
