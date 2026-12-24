"""Check RGB565 schedule pixels independently of the target LCD."""

import argparse
import hashlib
import pathlib
import struct
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

FIXTURE = CppTest(
    "schedule_raster_fixture",
    includes=(
        "board_geek",
        "power_core",
        "energy_schedule",
        "network_policy",
    ),
    sources=(
        "components/board_geek/schedule_raster.cpp",
        "components/energy_schedule/energy_schedule.cpp",
        "components/energy_schedule/schedule_cache.cpp",
        "components/energy_schedule/kyiv_time.cpp",
        "components/energy_schedule/schedule_display.cpp",
    ),
)


def verify(path, expected):
    """Verify exact cell colors, dimensions, and print golden hash."""
    data = path.read_bytes()
    assert len(data) == 135 * 240 * 2
    pixels = struct.unpack(">32400H", data)
    for i, color in enumerate(expected):
        assert (
            pixels[(140 + (i // 12) * 16) * 135 + 27 + (i % 12) * 8] == color
        )
    golden = {
        "planned": (
            "cd96ed79e2173b971462a2cd3d5401842966011e8654768cfbc29ed84e9f23b2"
        ),
        "expired": (
            "f1804bd4685c80c98cccf9c9a35d322000cd0ec725c650f9f32ab4d9b8b0ae49"
        ),
        "emergency": (
            "db88227e06b1b67c6fc8221ece90ffa93cdbaec3b27f07ce769cedc1c9679a4e"
        ),
    }
    assert hashlib.sha256(data).hexdigest() == golden[path.stem]
    print(path.stem, "golden pixels PASS")


def main():
    """Compile and render three synthetic screens, clean all outputs."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        folder = pathlib.Path(work)
        exe = folder / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        paths = [
            folder / (name + ".rgb565")
            for name in ("planned", "expired", "emergency")
        ]
        subprocess.run([str(exe), *map(str, paths)], check=True)
        verify(paths[0], [0x47E8, 0x9B3F, 0xF986, 0xFD20] + [0x9CF3] * 44)
        for path in paths[1:]:
            verify(path, [0x9CF3] * 48)


if __name__ == "__main__":
    main()
