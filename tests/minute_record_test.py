"""Independent little-endian minute history format and corruption tests."""
import argparse
import pathlib
import random
import struct
import subprocess
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
MISSING = (65535, 65535, 0, 0)


def seal(payload):
    """Append the IEEE CRC32."""
    return payload + struct.pack("<I", zlib.crc32(payload))


def record(boot, start, points, missing, phases):
    """Construct the exact schema independently of C++."""
    data = struct.pack("<4sB3x4B4xQQHH", b"PWMH", 1, 192, 168, 1, 23,
                       boot, start, points, missing)
    data += b"".join(struct.pack("<HHIH", *p) for p in phases) + b"\0\0"
    assert len(data) == 68
    return seal(data)


def fixtures():
    """Generate valid buckets and deliberate structural damage."""
    rng = random.Random(19)
    good = [record(7, 0, 1, 1, [MISSING] * 3),
            record(7, 60000, 3, 1, [(0, 4000, 4000, 2),
                                   (2300, 2300, 2300, 1), MISSING])]
    for i in range(100):
        count = rng.randrange(1, 61)
        phases = []
        for _ in range(3):
            samples = [rng.randrange(4001) for _ in range(rng.randrange(count+1))]
            phases.append((min(samples), max(samples), sum(samples), len(samples))
                          if samples else MISSING)
        good.append(record(2**64-1, i*60000, count, 0, phases))
    bad = []
    for item in good[:2]:
        for bit in range(72*8):
            data = bytearray(item)
            data[bit//8] ^= 1 << (bit%8)
            bad.append(bytes(data))
    for offset in (0, 4, 5, 6, 7, 12, 13, 14, 15, 24, 66, 67):
        data = bytearray(good[0][:-4])
        data[offset] ^= 1
        bad.append(seal(data))
    bad += [
        record(0, 0, 1, 1, [MISSING]*3),
        record(7, 1, 1, 1, [MISSING]*3),
        record(7, 0, 0, 0, [MISSING]*3),
        record(7, 0, 61, 0, [MISSING]*3),
        record(7, 0, 1, 2, [MISSING]*3),
        record(7, 0, 1, 1, [(0, 0, 0, 1), MISSING, MISSING]),
        record(7, 0, 2, 0, [(1, 2, 2, 2), MISSING, MISSING]),
        record(7, 0, 2, 0, [(1, 2, 4, 2), MISSING, MISSING]),
        record(7, 0, 1, 0, [(0, 1, 0, 1), MISSING, MISSING]),
        record(7, 0, 1, 0, [(4001, 4001, 4001, 1), MISSING, MISSING]),
        record(7, 0, 1, 0, [(0, 0, 0, 0), MISSING, MISSING]),
    ]
    return good, bad


def main():
    """Compile the production codec and compare exact output."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "minute"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-Icomponents/report_graphics/include",
                        "-Icomponents/power_core/include",
                        "-Icomponents/network_policy/include",
                        "components/report_graphics/minute_record.cpp",
                        "tests/minute_record_fixture.cpp", "-o", str(exe)],
                       cwd=ROOT, check=True)
        good, bad = fixtures()
        actual = subprocess.run([str(exe)], input=b"".join(good+bad),
                                capture_output=True, check=True).stdout
        assert actual == b"".join(b"Y"+r for r in good)+b"N"*len(bad)
        print(f"Minute record: PASS ({len(good)} valid, {len(bad)} rejected)")
        scan = pathlib.Path(tmp) / "scan"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-Icomponents/report_graphics/include",
                        "-Icomponents/power_core/include",
                        "-Icomponents/network_policy/include",
                        "components/report_graphics/minute_record.cpp",
                        "components/report_graphics/history_scan.cpp",
                        "tests/history_scan_test.cpp", "-o", str(scan)],
                       cwd=ROOT, check=True)
        subprocess.run([str(scan)], check=True)
        writer = pathlib.Path(tmp) / "writer"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-Icomponents/report_graphics/include",
                        "-Icomponents/power_core/include",
                        "-Icomponents/network_policy/include",
                        "components/report_graphics/minute_record.cpp",
                        "components/report_graphics/history_scan.cpp",
                        "tests/history_writer_test.cpp", "-o", str(writer)],
                       cwd=ROOT, check=True)
        subprocess.run([str(writer)], check=True)
        file_test = pathlib.Path(tmp) / "file-test"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-Icomponents/report_graphics/include",
                        "-Icomponents/power_core/include",
                        "-Icomponents/network_policy/include",
                        "components/report_graphics/minute_record.cpp",
                        "components/report_graphics/history_scan.cpp",
                        "tests/history_file_test.cpp", "-o", str(file_test)],
                       cwd=ROOT, check=True)
        subprocess.run([str(file_test)], check=True)
        store = pathlib.Path(tmp) / "store"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-Icomponents/report_graphics/include",
                        "-Icomponents/power_core/include",
                        "-Icomponents/network_policy/include",
                        "components/report_graphics/minute_record.cpp",
                        "components/report_graphics/history_scan.cpp",
                        "components/report_graphics/history_file_store.cpp",
                        "tests/history_file_store_test.cpp", "-o", str(store)],
                       cwd=ROOT, check=True)
        subprocess.run([str(store)], check=True)
        segment = pathlib.Path(tmp) / "segment"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-Icomponents/report_graphics/include",
                        "-Icomponents/power_core/include",
                        "-Icomponents/network_policy/include",
                        "components/report_graphics/minute_record.cpp",
                        "components/report_graphics/history_segment.cpp",
                        "tests/history_segment_test.cpp", "-o", str(segment)],
                       cwd=ROOT, check=True)
        subprocess.run([str(segment)], check=True)
        lifecycle = pathlib.Path(tmp) / "sd-lifecycle"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-Icomponents/board_geek/include",
                        "tests/sd_history_lifecycle_test.cpp", "-o", str(lifecycle)],
                       cwd=ROOT, check=True)
        subprocess.run([str(lifecycle)], check=True)








if __name__ == "__main__":
    main()
