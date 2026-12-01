"""Independent JSON decoder for the offline diagnostic API contract."""
import argparse
import json
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main():
    """Check typed fields, bounds, unknown states and exact allowlist."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/local_management/include", "-Icomponents/shelly_rpc/include",
            "-Icomponents/power_core/include", "-Icomponents/network_policy/include",
            "-Icomponents/energy_schedule/include",
            "components/local_management/status_json.cpp",
            "tests/status_json_fixture.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        lines = subprocess.check_output([str(exe)], text=True).splitlines()
        blank, partial, maximum, denied = map(json.loads, lines)
        for item in (blank, partial, maximum, denied):
            assert set(item) == {
                "schema", "uptime_ms", "network_ready", "measurement",
                "services", "resources", "forecast",
            }
            assert item["schema"] == 1
            assert set(item["measurement"]) == {"state", "voltage_v"}
            assert set(item["services"]) == {"telegram", "healthchecks"}
            assert set(item["forecast"]) == {"mode", "slot", "interval_end_utc"}
        assert blank["measurement"] == {"state": "unknown", "voltage_v": [None]*3}
        assert blank["resources"] is None
        assert partial["measurement"]["voltage_v"] == [230.2, 0.0, None]
        assert partial["forecast"]["slot"] == "planned_off"
        assert partial["forecast"]["interval_end_utc"] == 1796085000
        assert maximum["uptime_ms"] == 2**64-1
        assert maximum["measurement"]["voltage_v"] == [400.0, None, 0.1]
        assert maximum["resources"]["psram_free"] == 2**32-1
        assert denied["measurement"] == blank["measurement"]
        assert denied["resources"] is None
        assert denied["forecast"] == {
            "mode": "emergency", "slot": "unknown", "interval_end_utc": None,
        }
        assert denied["services"]["telegram"] == "unknown"
    print("Status JSON: PASS (independent parser, null/zero, allowlist, bounds)")


if __name__ == "__main__":
    main()
