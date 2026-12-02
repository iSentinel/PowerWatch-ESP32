"""Independent decode and semantic checks for the provisional V5 report."""
import argparse
import hashlib
import pathlib
import struct
import subprocess
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]


def decode(data):
    """Return indexed pixels after validating PNG framing."""
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    cursor, compressed = 8, bytearray()
    while cursor < len(data):
        n, kind = struct.unpack_from(">I4s", data, cursor)
        body = data[cursor + 8:cursor + 8 + n]
        assert zlib.crc32(kind + body) == struct.unpack_from(">I", data, cursor+8+n)[0]
        if kind == b"IHDR":
            assert struct.unpack(">IIBBBBB", body) == (720, 480, 4, 3, 0, 0, 0)
        if kind == b"IDAT":
            compressed.extend(body)
        cursor += 12+n
    assert cursor == len(data)
    raw = zlib.decompress(compressed)
    assert len(raw) == 361*480
    rows = []
    for y in range(480):
        row = raw[y*361:(y+1)*361]
        assert row[0] == 0
        rows.append(bytes(v for b in row[1:] for v in (b >> 4, b & 15)))
    return rows


def verify(rows):
    """Verify gaps, zero, max, label pixels, and separate phase colors."""
    assert rows[141][116] == 5  # 230 V: y=178-37
    assert all(rows[y][402] != 5 for y in range(114, 179))  # missing L1
    assert rows[266][402] == 6  # 240 V: y=304-38
    assert all(rows[y][259] != 6 for y in range(240, 305))
    assert rows[430][116] == 7  # real zero
    assert rows[366][402] == 7  # real 400 V
    assert all(rows[y][x] != 6 for y in range(114, 179) for x in range(116,689))
    assert any(3 in row[20:220] for row in rows[13:41])
    assert any(4 in row[558:630] for row in rows[210:224])  # missing latest L2
    digest = hashlib.sha256(b"".join(rows)).hexdigest()
    assert digest == "a0e483502f093d1ceee5d2f2ace0eaaa5e04851d99cb3aeee6812c541155300c"
    print("Golden pixel SHA256:", digest)


def verify_timed(rows):
    """Check irregular x placement, same-column and long-gap behavior."""
    assert rows[141][116] == 5 and rows[140][116] == 5
    assert rows[138][127] == 5
    assert rows[136][630] == 5
    assert rows[135][688] == 5
    assert all(rows[y][400] < 5 for y in range(114,179))
    assert rows[430][116] == 7 and rows[366][116] == 7
    assert all(rows[y][400] < 5 for y in range(366,431))
    assert any(4 in row[116:212] for row in rows[457:471])
    assert any(4 in row[592:688] for row in rows[457:471])
    digest = hashlib.sha256(b"".join(rows)).hexdigest()
    assert digest == "3cad066935702bbcc3382fc26c24381fba6a6f7a2b4b88ae0cf0332992ae17f8"
    print("Timed golden pixel SHA256:", digest)


def main():
    """Compile in scratch and decode without a target SDK or network."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "report"
        png = pathlib.Path(tmp) / "report.png"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/report_graphics/include",
            "components/report_graphics/indexed_png.cpp",
            "components/report_graphics/report_font.cpp",
            "components/report_graphics/voltage_report.cpp",
            "tests/voltage_report_fixture.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        timed = pathlib.Path(tmp) / "timed.png"
        subprocess.run([str(exe), str(png), str(timed)], check=True)
        data = png.read_bytes()
        assert len(data) == 181551
        verify(decode(data))
        assert len(timed.read_bytes()) == 181551
        verify_timed(decode(timed.read_bytes()))
        history = pathlib.Path(tmp) / "history"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/report_graphics/include", "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include",
            "components/report_graphics/indexed_png.cpp",
            "components/report_graphics/report_font.cpp",
            "components/report_graphics/voltage_report.cpp",
            "components/report_graphics/history_projection.cpp",
            "tests/history_projection_test.cpp", "-o", str(history),
        ], cwd=ROOT, check=True)
        subprocess.run([str(history)], check=True)
        ring = pathlib.Path(tmp) / "ring"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/report_graphics/include", "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include",
            "components/report_graphics/indexed_png.cpp",
            "components/report_graphics/report_font.cpp",
            "components/report_graphics/voltage_report.cpp",
            "components/report_graphics/history_projection.cpp",
            "components/report_graphics/history_ring.cpp",
            "tests/history_ring_test.cpp", "-o", str(ring),
        ], cwd=ROOT, check=True)
        subprocess.run([str(ring)], check=True)
        adapter = pathlib.Path(tmp) / "history-adapter"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/report_graphics/include", "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
            "components/report_graphics/indexed_png.cpp",
            "components/report_graphics/report_font.cpp",
            "components/report_graphics/voltage_report.cpp",
            "components/report_graphics/history_projection.cpp",
            "components/report_graphics/history_ring.cpp",
            "components/report_graphics/history_measurement.cpp",
            "tests/history_measurement_test.cpp", "-o", str(adapter),
        ], cwd=ROOT, check=True)
        subprocess.run([str(adapter)], check=True)
        collector = pathlib.Path(tmp) / "collector"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/report_graphics/include", "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
            "components/report_graphics/indexed_png.cpp",
            "components/report_graphics/report_font.cpp",
            "components/report_graphics/voltage_report.cpp",
            "components/report_graphics/history_projection.cpp",
            "components/report_graphics/history_ring.cpp",
            "components/report_graphics/history_measurement.cpp",
            "components/report_graphics/history_collector.cpp",
            "-DCONFIG_POWERWATCH_HISTORY_QA=1", "main/history_qa.cpp",
            "tests/history_collector_test.cpp", "-o", str(collector),
        ], cwd=ROOT, check=True)
        subprocess.run([str(collector)], check=True)
        aggregate = pathlib.Path(tmp) / "aggregate"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/report_graphics/include", "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include",
            "components/report_graphics/minute_aggregate.cpp",
            "tests/minute_aggregate_test.cpp", "-o", str(aggregate),
        ], cwd=ROOT, check=True)
        subprocess.run([str(aggregate)], check=True)





    print("V5 report independent decode: PASS")


if __name__ == "__main__":
    main()
