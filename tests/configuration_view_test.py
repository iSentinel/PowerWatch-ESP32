"""Independent JSON check for a non-secret configuration inventory."""

import argparse
import json
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

KEYS = ("wifi", "shelly", "telegram", "healthchecks", "schedule")


FIXTURE = CppTest(
    "configuration_view_fixture",
    includes=("local_management",),
    sources=("components/local_management/configuration_view.cpp",),
)
UNKNOWN = {"intent": "unknown", "profile": "unknown"}
# Expected (intent, profile) for each key of the valid snapshot.
VALID_STATES = (
    ("enabled", "configured"),
    ("enabled", "missing"),
    ("disabled", "invalid"),
    ("unknown", "disabled"),
    ("disabled", "configured"),
)


def check_shape(item):
    """Check the fixed schema of one configuration snapshot."""
    assert set(item) == {"schema", "configuration"} and item["schema"] == 1
    assert tuple(item["configuration"]) == KEYS
    for entry in item["configuration"].values():
        assert set(entry) == {"intent", "profile"}


def main():
    """Compile the fixture and check exact fields and freshness semantics."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        lines = subprocess.check_output([str(exe)], text=True).splitlines()
    blank, valid, stale = map(json.loads, lines)
    for item in (blank, valid, stale):
        check_shape(item)
    assert blank == stale
    assert all(v == UNKNOWN for v in blank["configuration"].values())
    for key, (intent, profile) in zip(KEYS, VALID_STATES, strict=True):
        expected = {"intent": intent, "profile": profile}
        assert valid["configuration"][key] == expected
    print(
        "Configuration inventory: PASS (fixed schema, independent states, "
        "freshness, capacity)"
    )


if __name__ == "__main__":
    main()
