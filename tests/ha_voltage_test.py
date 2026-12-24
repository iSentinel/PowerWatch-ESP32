"""Validate offline Home Assistant discovery and scalar measurement
messages.
"""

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
    "ha_voltage_fixture",
    includes=(
        "ha_projection",
        "local_management",
        "network_policy",
        "power_core",
        "shelly_rpc",
        "energy_schedule",
    ),
    sources=("components/ha_projection/ha_voltage.cpp",),
    flags=("-Wformat", "-Werror=format-security"),
)
DEVICE = "powerwatch_1234567890abcdef"
AVAILABILITY = "powerwatch/1234567890abcdef/availability"
CONFIG_FIELDS = {
    "name",
    "unique_id",
    "state_topic",
    "device_class",
    "state_class",
    "unit_of_measurement",
    "expire_after",
    "device",
    "availability_topic",
}


def check_discovery(rows, phase):
    """Check the discovery message and first state for one phase."""
    topic, payload, retain = rows[(phase - 1) * 2]
    state_topic, value, state_retain = rows[(phase - 1) * 2 + 1]
    config = json.loads(payload)
    assert topic == f"homeassistant/sensor/{DEVICE}_l{phase}/config"
    assert set(config) == CONFIG_FIELDS
    assert config["state_topic"] == state_topic
    assert config["availability_topic"] == AVAILABILITY
    assert config["unique_id"] == f"{DEVICE}_l{phase}"
    assert config["device"] == {"identifiers": [DEVICE], "name": "PowerWatch"}
    assert (
        config["device_class"],
        config["state_class"],
        config["unit_of_measurement"],
        config["expire_after"],
    ) == ("voltage", "measurement", "V", 10)
    assert retain == "1" and state_retain == "0"
    assert value == ("230.2", "0.0", "None")[phase - 1]


def check_startup(rows):
    """Check later states and the offline/online startup sequence."""
    assert [row[1] for row in rows[6:10]] == ["230.2", "None", "None", "None"]
    assert all(row[2] == "0" for row in rows[6:10])
    startup = rows[10:]
    assert startup[0] == [AVAILABILITY, "offline", "1"]
    assert startup[-1] == [AVAILABILITY, "online", "1"]
    assert startup[1:4] == rows[0:6:2]
    assert startup[4:7] == rows[1:6:2]


def main():
    """Compile the fixture and independently verify all message contracts."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        output = subprocess.check_output([str(exe)], text=True)
    rows = [line.split("\t") for line in output.splitlines()]
    assert len(rows) == 18
    for phase in range(1, 4):
        check_discovery(rows, phase)
    check_startup(rows)
    print(
        "HA voltage projection: PASS (3 discovery entities, zero/unknown, "
        "stale, fixed topics)"
    )


if __name__ == "__main__":
    main()
