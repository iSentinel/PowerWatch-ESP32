"""Independently decode forecast report PNGs and verify exact pixels."""

import argparse
import hashlib
import pathlib
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402


def decode(data):
    """Validate framing and reconstruct four-bit palette indices."""
    assert len(data) == 121071 and data[:8] == b"\x89PNG\r\n\x1a\n"
    cursor, kinds, compressed = 8, [], bytearray()
    while cursor < len(data):
        size, kind = struct.unpack_from(">I4s", data, cursor)
        body = data[cursor + 8 : cursor + 8 + size]
        assert (
            zlib.crc32(kind + body)
            == struct.unpack_from(">I", data, cursor + 8 + size)[0]
        )
        kinds.append(kind)
        if kind == b"IHDR":
            assert struct.unpack(">IIBBBBB", body) == (720, 320, 4, 3, 0, 0, 0)
        elif kind == b"PLTE":
            assert len(body) == 24
        elif kind == b"IDAT":
            compressed.extend(body)
        cursor += 12 + size
    assert cursor == len(data)
    assert kinds == [b"IHDR", b"PLTE"] + [b"IDAT"] * 322 + [b"IEND"]
    raw = zlib.decompress(compressed)
    assert len(raw) == 361 * 320
    rows = []
    for y in range(320):
        scan = raw[y * 361 : (y + 1) * 361]
        assert not scan[0]
        rows.append(bytes(v for b in scan[1:] for v in (b >> 4, b & 15)))
    return rows


def verify(path, expected):
    """Check all forecast cells and ensure stale time fields are blank."""
    rows = decode(path.read_bytes())
    for i, color in enumerate(expected):
        x = 24 + i * 14
        assert rows[188][x : x + 12] == bytes([color]) * 12
    if path.stem != "planned":
        assert all(
            2 not in row[36:348] and 2 not in row[372:684]
            for row in rows[133:147]
        )
    else:
        assert any(2 in row[36:348] for row in rows[133:147])
        assert any(2 in row[372:684] for row in rows[133:147])
    golden = {
        "planned": (
            "db1e65fa9ddaf8198b8038df705f32bd2221e646784184ffca9715c46d7ac190"
        ),
        "expired": (
            "0523afb41c25b9030ebe4a0477b28184b60f3a4eb4967361227610e78eb979c2"
        ),
        "emergency": (
            "ae2c71edc12240b853afea6e3307f75096fa89e4901f6eeb426091ba7de17ff0"
        ),
    }
    assert hashlib.sha256(b"".join(rows)).hexdigest() == golden[path.stem]
    print(path.stem, "forecast golden pixels PASS")


FIXTURE = CppTest(
    "schedule_report_fixture",
    includes=("report_graphics", "energy_schedule", "network_policy"),
    sources=(
        "components/report_graphics/indexed_png.cpp",
        "components/report_graphics/report_font.cpp",
        "components/report_graphics/schedule_report.cpp",
        "components/energy_schedule/energy_schedule.cpp",
        "components/energy_schedule/schedule_cache.cpp",
        "components/energy_schedule/kyiv_time.cpp",
        "components/energy_schedule/schedule_display.cpp",
    ),
)


def main():
    """Compile and render only synthetic input in temporary storage."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        work = pathlib.Path(directory)
        exe = work / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        paths = [
            work / (name + ".png")
            for name in ("planned", "expired", "emergency")
        ]
        subprocess.run([str(exe), *map(str, paths)], check=True)
        verify(paths[0], [4, 7, 5, 6] + [3] * 44)
        for path in paths[1:]:
            verify(path, [3] * 48)


if __name__ == "__main__":
    main()
