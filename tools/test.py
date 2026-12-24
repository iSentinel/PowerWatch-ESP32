#!/usr/bin/env python3
"""Compile and run host checks without installing dependencies.

Every check is listed in tools/host_tests.py. By default all of them
run in order; the first failure stops the run.

Examples:
    python3 tools/test.py                      # run everything
    python3 tools/test.py --list               # show check names
    python3 tools/test.py --only button_test   # run one check
    python3 tools/test.py --cxx clang++        # use another compiler

Also stop on memory errors and undefined behaviour:
    python3 tools/test.py --cxx "$PWD/tools/sanitize_cxx.sh"
"""

from __future__ import annotations

import argparse
import pathlib
import subprocess
import sys
import tempfile

from host_build import CppTest, build_and_run, run_python_check
from host_tests import HOST_CHECKS


def parse_args() -> argparse.Namespace:
    """Read the command-line options."""
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument(
        "--cxx", default="g++", help="C++ compiler to use (default: g++)"
    )
    parser.add_argument(
        "--list", action="store_true", help="print check names and exit"
    )
    parser.add_argument(
        "--only",
        action="append",
        metavar="NAME",
        help="run only this check; repeat to run several",
    )
    return parser.parse_args()


def select_checks(names: list[str] | None) -> list:
    """Return the checks to run, keeping the order of HOST_CHECKS.

    Exits with an error message if a requested name does not exist.
    """
    if not names:
        return list(HOST_CHECKS)
    known = {check.name for check in HOST_CHECKS}
    unknown = sorted(set(names) - known)
    if unknown:
        sys.exit(f"Host QA: unknown check: {', '.join(unknown)}")
    return [check for check in HOST_CHECKS if check.name in names]


def run_checks(checks: list, cxx: str) -> None:
    """Run each check in a fresh temporary folder for build output."""
    with tempfile.TemporaryDirectory() as directory:
        work_dir = pathlib.Path(directory)
        for check in checks:
            if isinstance(check, CppTest):
                build_and_run(cxx, check, work_dir)
            else:
                run_python_check(check, cxx)


def main() -> int:
    """Run the selected host checks and print one PASS or FAIL line."""
    args = parse_args()
    if args.list:
        for check in HOST_CHECKS:
            print(check.name)
        return 0
    try:
        run_checks(select_checks(args.only), args.cxx)
    except (OSError, subprocess.SubprocessError) as exc:
        print(f"Host QA: FAIL: {exc}", file=sys.stderr)
        return 1
    print("Host QA: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
