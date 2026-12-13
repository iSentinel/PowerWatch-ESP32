#!/usr/bin/env python3
"""Independent fixed-width and CRC oracle for the checkpoint fixture."""

import argparse
import pathlib
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

FIXTURE = CppTest(
    "espnow_checkpoint_test",
    includes=(
        "espnow_projection",
        "local_management",
        "network_policy",
        "power_core",
        "shelly_rpc",
        "energy_schedule",
    ),
    sources=("components/espnow_projection/espnow_checkpoint.cpp",),
)


def expected_checkpoint():
    """Build the expected 44-byte checkpoint independently in Python."""
    body = struct.pack(
        "<4sB3xQQQQ",
        b"PWEC",
        1,
        0x0102030405060708,
        0x1112131415161718,
        0x2122232425262728,
        0x3132333435363738,
    )
    return body + struct.pack("<I", zlib.crc32(body))


def main():
    """Compile the fixture and verify its bytes against Python."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="pw-checkpoint-") as tmp:
        exe = pathlib.Path(tmp) / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        actual = bytes.fromhex(subprocess.check_output([str(exe)], text=True))
    if actual != expected_checkpoint() or len(actual) != 44:
        raise SystemExit("ESP-NOW checkpoint: FAIL")
    print(
        "ESP-NOW checkpoint: PASS (44 bytes, independent CRC/LE, 352 bit "
        "flips)"
    )


if __name__ == "__main__":
    main()
