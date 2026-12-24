"""Check the GEEK board header, SDK defaults and partition capacity
together.
"""

import argparse
import csv
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

MIB = 1024 * 1024


FIXTURE = CppTest(
    "board_profile_fixture",
    includes=("boards/waveshare_s3_geek",),
)


def memory_pin_compatible(pins, octal):
    """Reject duplicate, nonexistent and memory-reserved GPIOs."""
    allowed = set(range(22)) | set(range(33, 49))
    if octal:
        allowed -= set(range(33, 38))
    return len(set(pins)) == len(pins) and all(pin in allowed for pin in pins)


def octal_candidate_fixture():
    """Check a partial community pin map, not an admitted board profile."""
    # LCD MOSI/SCLK/CS/DC/RST/BL, SD D0/CMD/CLK/D3/D1/D2, RGB.
    # Source: docs/board-profiles.md, ESP3D LCD-1.47 pin table.
    pins = (45, 40, 42, 41, 39, 48, 16, 15, 14, 21, 18, 17, 38)
    assert memory_pin_compatible(pins, octal=True)
    for reserved in range(26, 38):
        assert not memory_pin_compatible((reserved,), octal=True)
    for invalid in (-1, 22, 23, 24, 25, 49):
        assert not memory_pin_compatible((invalid,), octal=True)
    for i, _ in enumerate(pins):
        for reserved in range(33, 38):
            altered = pins[:i] + (reserved,) + pins[i + 1 :]
            assert not memory_pin_compatible(altered, octal=True)
    assert not memory_pin_compatible(pins + (pins[0],), octal=True)
    print("Octal PSRAM candidate pin conflict fixtures: PASS")


def board(cxx):
    """Compile the actual board constants, rather than parse C++ source."""
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        build_program(cxx, FIXTURE, exe)
        identity, pins = subprocess.check_output(
            [str(exe)], text=True
        ).splitlines()
    name, flash, psram, width, height = identity.split()
    assert name == "waveshare_s3_geek"
    assert (int(flash), int(psram), int(width), int(height)) == (
        16 * MIB,
        2 * MIB,
        135,
        240,
    )
    actual_pins = tuple(map(int, pins.split()))
    assert actual_pins == (12, 11, 10, 8, 9, 7, 0, 36, 35, 37, 33, 38, 34)
    assert memory_pin_compatible(actual_pins, octal=False)
    assert not memory_pin_compatible(actual_pins, octal=True)
    return int(flash)


def sdk_defaults():
    """Validate the current single-board compile-time memory selection."""
    values = dict(
        line.split("=", 1)
        for line in (ROOT / "sdkconfig.defaults").read_text().splitlines()
        if line.startswith("CONFIG_") and "=" in line
    )
    for key in (
        "ESPTOOLPY_FLASHSIZE_16MB",
        "PARTITION_TABLE_CUSTOM",
        "SPIRAM",
        "SPIRAM_MODE_QUAD",
        "SPIRAM_SPEED_40M",
        "SPIRAM_USE_MALLOC",
    ):
        assert values["CONFIG_" + key] == "y"
    assert (
        values["CONFIG_PARTITION_TABLE_CUSTOM_FILENAME"] == '"partitions.csv"'
    )
    assert values.get("CONFIG_SPIRAM_MODE_OCT") != "y"


def partition_capacity(flash):
    """Check exact OTA symmetry and all declared regions against flash."""
    with (ROOT / "partitions.csv").open(newline="") as stream:
        rows = list(
            csv.reader(
                line
                for line in stream
                if line.strip() and not line.lstrip().startswith("#")
            )
        )
    regions = {}
    for name, kind, subtype, offset, size, flags in rows:
        assert name not in regions
        begin, length = int(offset, 0), int(size, 0)
        assert begin >= 0x11000 and length > 0 and begin + length <= flash
        regions[name] = (begin, length, kind, subtype)
    assert regions["ota_0"] == (0x20000, 6 * MIB, "app", "ota_0")
    assert regions["ota_1"] == (0x620000, 6 * MIB, "app", "ota_1")
    ordered = sorted(regions.values())
    for left, right in zip(ordered, ordered[1:]):
        assert left[0] + left[1] <= right[0]


def main():
    """Check the baseline; do not infer physical board identity."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    flash = board(args.cxx)
    sdk_defaults()
    partition_capacity(flash)
    octal_candidate_fixture()
    print(
        "GEEK board profile: PASS (pins, 16 MiB flash, 2 MiB PSRAM, LCD, "
        "symmetric OTA)"
    )


if __name__ == "__main__":
    main()
