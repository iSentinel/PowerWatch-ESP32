#!/usr/bin/env python3
"""Independent fixed-width and CRC oracle for the checkpoint fixture."""
import argparse
import pathlib
import struct
import subprocess
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main():
    """Compile the fixture and verify its bytes against Python."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="pw-checkpoint-") as tmp:
        exe = pathlib.Path(tmp) / "fixture"
        includes = ("espnow_projection", "local_management", "network_policy",
                    "power_core", "shelly_rpc", "energy_schedule")
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            *[f"-Icomponents/{name}/include" for name in includes],
            "components/espnow_projection/espnow_checkpoint.cpp",
            "tests/espnow_checkpoint_test.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        actual = bytes.fromhex(subprocess.check_output([str(exe)], text=True))
    body = struct.pack("<4sB3xQQQQ", b"PWEC", 1,
                       0x0102030405060708, 0x1112131415161718,
                       0x2122232425262728, 0x3132333435363738)
    expected = body + struct.pack("<I", zlib.crc32(body))
    if actual != expected or len(actual) != 44:
        raise SystemExit("ESP-NOW checkpoint: FAIL")
    print("ESP-NOW checkpoint: PASS (44 bytes, independent CRC/LE, 352 bit flips)")


if __name__ == "__main__":
    main()
