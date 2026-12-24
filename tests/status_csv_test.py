"""Independent CSV parser and JSON equivalence for offline status snapshots."""

import argparse
import csv
import io
import json
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

FIELDS = (
    "schema",
    "uptime_ms",
    "network_ready",
    "supply",
    "l1_v",
    "l2_v",
    "l3_v",
    "telegram",
    "healthchecks",
    "internal_free_b",
    "internal_min_b",
    "internal_largest_b",
    "psram_free_b",
    "forecast_mode",
    "forecast_slot",
    "forecast_interval_end_utc",
)


def validate(prefix):
    """Check exact schema, CRLF, numeric/null equivalence and inert cells."""
    raw = prefix.with_suffix(".csv").read_bytes()
    assert raw.endswith(b"\r\n") and raw.count(b"\r\n") == 2
    text = raw.decode("ascii")
    reader = csv.DictReader(io.StringIO(text, newline=""))
    assert tuple(reader.fieldnames) == FIELDS
    rows = list(reader)
    assert len(rows) == 1 and set(rows[0]) == set(FIELDS)
    row = rows[0]
    assert all(
        value is not None and not value.startswith(("=", "+", "-", "@"))
        for value in row.values()
    )
    data = json.loads(prefix.with_suffix(".json").read_text())
    assert int(row["schema"]) == data["schema"]
    assert int(row["uptime_ms"]) == data["uptime_ms"]
    assert row["network_ready"] == str(data["network_ready"]).lower()
    assert row["supply"] == data["measurement"]["state"]
    for i, name in enumerate(("l1_v", "l2_v", "l3_v")):
        assert (float(row[name]) if row[name] else None) == data[
            "measurement"
        ]["voltage_v"][i]
    for name in ("telegram", "healthchecks"):
        assert row[name] == data["services"][name]
    for name in (
        "internal_free",
        "internal_min",
        "internal_largest",
        "psram_free",
    ):
        expected = data["resources"][name] if data["resources"] else None
        cell = row[name + "_b"]
        assert (int(cell) if cell else None) == expected
    assert row["forecast_mode"] == data["forecast"]["mode"]
    assert row["forecast_slot"] == data["forecast"]["slot"]
    end = row["forecast_interval_end_utc"]
    assert (int(end) if end else None) == data["forecast"]["interval_end_utc"]
    return row


FIXTURE = CppTest(
    "status_csv_fixture",
    includes=(
        "local_management",
        "shelly_rpc",
        "power_core",
        "network_policy",
        "energy_schedule",
    ),
    sources=(
        "components/local_management/status_csv.cpp",
        "components/local_management/status_json.cpp",
    ),
)
EXPORTS = (
    "blank",
    "partial",
    "maximum",
    "denied",
    "invalid_slot",
    "invalid_time",
    "stale_resources",
    "future_resources",
)
RESOURCE_FIELDS = (
    "internal_free_b",
    "internal_min_b",
    "internal_largest_b",
    "psram_free_b",
)


def check_rows(rows):
    """Check the field values that each synthetic export must have."""
    assert rows["partial"]["l2_v"] == "0.0" and not rows["partial"]["l3_v"]
    assert rows["maximum"]["uptime_ms"] == str(2**64 - 1)
    assert not rows["denied"]["l1_v"]
    assert not rows["denied"]["internal_free_b"]
    assert rows["invalid_slot"]["forecast_slot"] == "unknown"
    assert not rows["invalid_slot"]["forecast_interval_end_utc"]
    assert not rows["invalid_time"]["forecast_interval_end_utc"]
    for name in ("stale_resources", "future_resources"):
        assert all(not rows[name][key] for key in RESOURCE_FIELDS)


def main():
    """Build and parse eight synthetic exports without persisting artifacts."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        work = pathlib.Path(directory)
        exe = work / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        subprocess.run([str(exe), str(work)], check=True)
        check_rows({name: validate(work / name) for name in EXPORTS})
    print(
        "Status CSV: PASS (eight fixtures, exact fields, JSON parity, no "
        "formula cells)"
    )


if __name__ == "__main__":
    main()
