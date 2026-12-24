"""Compile fixture and independently decode its indexed PNG."""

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
    "indexed_png_fixture",
    includes=("report_graphics",),
    sources=("components/report_graphics/indexed_png.cpp",),
)


def verify_png(data):
    """Check every chunk and reconstruct odd-width packed pixels."""
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    cursor, chunks, compressed = 8, [], bytearray()
    while cursor < len(data):
        size, kind = struct.unpack_from(">I4s", data, cursor)
        payload = data[cursor + 8 : cursor + 8 + size]
        (expected,) = struct.unpack_from(">I", data, cursor + 8 + size)
        assert zlib.crc32(kind + payload) == expected
        chunks.append(kind)
        if kind == b"IHDR":
            assert struct.unpack(">IIBBBBB", payload) == (7, 5, 4, 3, 0, 0, 0)
        elif kind == b"PLTE":
            assert payload == bytes(
                (5, 12, 20, 32, 210, 160, 230, 180, 50, 240, 245, 250)
            )
        elif kind == b"IDAT":
            compressed.extend(payload)
        cursor += size + 12
    assert cursor == len(data)
    assert chunks == [b"IHDR", b"PLTE"] + [b"IDAT"] * 7 + [b"IEND"]
    decoder = zlib.decompressobj()
    raw = decoder.decompress(compressed) + decoder.flush()
    assert decoder.eof and not decoder.unused_data and len(raw) == 25
    for y in range(5):
        scan = raw[y * 5 : (y + 1) * 5]
        assert scan[0] == 0 and scan[-1] & 15 == 0
        indices = [v for b in scan[1:] for v in (b >> 4, b & 15)]
        assert indices[:7] == [(x + y) % 4 for x in range(7)]


def main():
    """Use scratch only; retain no generated PNG or executable."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "fixture"
        png = pathlib.Path(tmp) / "fixture.png"
        build_program(args.cxx, FIXTURE, exe)
        subprocess.run([str(exe), str(png)], check=True)
        verify_png(png.read_bytes())
    print("Independent PNG decode: PASS (CRC, zlib/Adler, exact pixels)")


if __name__ == "__main__":
    main()
