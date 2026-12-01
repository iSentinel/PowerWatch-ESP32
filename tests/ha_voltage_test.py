"""Validate offline Home Assistant discovery and scalar measurement messages."""
import argparse
import json
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main():
    """Compile the fixture and independently verify all message contracts."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic", "-Wformat", "-Werror=format-security",
            *[f"-Icomponents/{name}/include" for name in (
                "ha_projection", "local_management", "network_policy",
                "power_core", "shelly_rpc", "energy_schedule")],
            "components/ha_projection/ha_voltage.cpp",
            "tests/ha_voltage_fixture.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        rows = [line.split("\t") for line in subprocess.check_output(
            [str(exe)], text=True).splitlines()]
    assert len(rows) == 18
    for phase in range(1, 4):
        topic, payload, retain = rows[(phase-1)*2]
        state_topic, value, state_retain = rows[(phase-1)*2+1]
        config = json.loads(payload)
        assert topic == f"homeassistant/sensor/powerwatch_1234567890abcdef_l{phase}/config"
        assert set(config) == {"name", "unique_id", "state_topic", "device_class",
                               "state_class", "unit_of_measurement", "expire_after", "device",
                               "availability_topic"}
        assert config["state_topic"] == state_topic
        assert config["availability_topic"] == "powerwatch/1234567890abcdef/availability"
        assert config["unique_id"] == f"powerwatch_1234567890abcdef_l{phase}"
        assert config["device"] == {"identifiers": ["powerwatch_1234567890abcdef"],
                                    "name": "PowerWatch"}
        assert (config["device_class"], config["state_class"],
                config["unit_of_measurement"], config["expire_after"]) == (
                    "voltage", "measurement", "V", 10)
        assert retain == "1" and state_retain == "0"
        assert value == ("230.2", "0.0", "None")[phase-1]
    assert [row[1] for row in rows[6:10]] == ["230.2", "None", "None", "None"]
    assert all(row[2] == "0" for row in rows[6:10])
    startup = rows[10:]
    assert startup[0] == ["powerwatch/1234567890abcdef/availability", "offline", "1"]
    assert startup[-1] == ["powerwatch/1234567890abcdef/availability", "online", "1"]
    assert startup[1:4] == rows[0:6:2]
    assert startup[4:7] == rows[1:6:2]
    print("HA voltage projection: PASS (3 discovery entities, zero/unknown, stale, fixed topics)")


if __name__ == "__main__":
    main()
