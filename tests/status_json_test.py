"""Independent JSON decoder for the offline diagnostic API contract."""

import argparse
import json
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

FIXTURE = CppTest(
    "status_json_fixture",
    includes=(
        "local_management",
        "shelly_rpc",
        "power_core",
        "network_policy",
        "energy_schedule",
    ),
    sources=("components/local_management/status_json.cpp",),
)
TOP_FIELDS = {
    "schema",
    "uptime_ms",
    "network_ready",
    "measurement",
    "services",
    "resources",
    "forecast",
}


def check_shape(item):
    """Check that one decoded snapshot has exactly the allowed fields."""
    assert set(item) == TOP_FIELDS
    assert item["schema"] == 1
    assert set(item["measurement"]) == {"state", "voltage_v"}
    assert set(item["services"]) == {"telegram", "healthchecks"}
    assert set(item["forecast"]) == {"mode", "slot", "interval_end_utc"}


def check_values(blank, partial, maximum, denied):
    """Check unknown, zero, maximum and denied values in each snapshot."""
    unknown = {"state": "unknown", "voltage_v": [None] * 3}
    assert blank["measurement"] == unknown
    assert blank["resources"] is None
    assert partial["measurement"]["voltage_v"] == [230.2, 0.0, None]
    assert partial["forecast"]["slot"] == "planned_off"
    assert partial["forecast"]["interval_end_utc"] == 1796085000
    assert maximum["uptime_ms"] == 2**64 - 1
    assert maximum["measurement"]["voltage_v"] == [400.0, None, 0.1]
    assert maximum["resources"]["psram_free"] == 2**32 - 1
    assert denied["measurement"] == blank["measurement"]
    assert denied["resources"] is None
    assert denied["forecast"] == {
        "mode": "emergency",
        "slot": "unknown",
        "interval_end_utc": None,
    }
    assert denied["services"]["telegram"] == "unknown"


def main():
    """Check typed fields, bounds, unknown states and exact allowlist."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        lines = subprocess.check_output([str(exe)], text=True).splitlines()
    snapshots = list(map(json.loads, lines))
    assert len(snapshots) == 4
    for item in snapshots:
        check_shape(item)
    check_values(*snapshots)
    print(
        "Status JSON: PASS (independent parser, null/zero, allowlist, bounds)"
    )


if __name__ == "__main__":
    main()
