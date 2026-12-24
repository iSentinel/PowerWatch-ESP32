"""Validate bounded firmware timezone conversion against system IANA
zoneinfo.
"""

import argparse
import datetime as dt
import pathlib
import subprocess
import sys
import tempfile
from zoneinfo import ZoneInfo

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

ZONE = ZoneInfo("Europe/Kyiv")


FIXTURE = CppTest(
    "kyiv_time_fixture",
    includes=("energy_schedule",),
    sources=("components/energy_schedule/kyiv_time.cpp",),
)


def oracle(fields):
    """Reject nonexistent or ambiguous times unless offset resolves the
    fold.
    """
    *civil, offset = fields
    if civil[0] not in (2026, 2027) or offset not in (0, 120, 180):
        return "invalid"
    try:
        local = dt.datetime(*civil)
    except ValueError:
        return "invalid"
    matches = set()
    for fold in (0, 1):
        aware = local.replace(tzinfo=ZONE, fold=fold)
        utc = aware.astimezone(dt.timezone.utc)
        if utc.astimezone(ZONE).replace(tzinfo=None) != local:
            continue
        if offset and aware.utcoffset() != dt.timedelta(minutes=offset):
            continue
        matches.add(int(utc.timestamp()))
    return str(matches.pop()) if len(matches) == 1 else "invalid"


def cases():
    """Every local hour plus quarter-hour transition boundaries and bad
    dates.
    """
    result = []
    day = dt.date(2026, 1, 1)
    while day.year <= 2027:
        for hour in range(24):
            result.append((day.year, day.month, day.day, hour, 0, 0, 0))
        day += dt.timedelta(days=1)
    for year, month, day in (
        (2026, 3, 29),
        (2026, 10, 25),
        (2027, 3, 28),
        (2027, 10, 31),
    ):
        for hour in range(1, 6):
            for minute in (0, 15, 30, 45, 59):
                for offset in (0, 120, 180, 60):
                    result.append((year, month, day, hour, minute, 59, offset))
    result.extend(
        [
            (2026, 2, 29, 0, 0, 0, 0),
            (2028, 1, 1, 0, 0, 0, 0),
            (2026, 12, 1, 24, 0, 0, 0),
            (2026, 0, 1, 0, 0, 0, 0),
            (2027, 1, 1, 0, 0, 60, 0),
        ]
    )
    return result


def main():
    """Compile in a temporary directory and compare every response."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    inputs = cases()
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        run = subprocess.run(
            [str(exe)],
            input="".join(" ".join(map(str, item)) + "\n" for item in inputs),
            text=True,
            capture_output=True,
            check=True,
            timeout=20,
        )
        expected = [oracle(item) for item in inputs]
        assert run.stdout.splitlines() == expected
    print(f"Europe/Kyiv zoneinfo oracle: PASS ({len(inputs)} cases)")


if __name__ == "__main__":
    main()
