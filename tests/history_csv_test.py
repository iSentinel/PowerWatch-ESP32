"""Parse bounded synthetic RAM history pages independently."""
import argparse
import csv
import io
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
HEADER = ["schema", "meter_ipv4", "boot_id", "observed_ms",
          "l1_v", "l2_v", "l3_v"]


def verify(raw):
    """Check all 120 rows, order, CRLF and repeated page schemas."""
    assert raw.endswith(b"\r\n")
    assert raw.count(b"\r\n") == 128
    rows = list(csv.reader(io.StringIO(raw.decode("ascii"), newline="")))
    maximum = 2**64 - 1
    observed = []
    for i in range(0, len(rows), 17):
        page = rows[i:i+17]
        assert page[0] == HEADER
        assert 1 < len(page) <= 17
        for row in page[1:]:
            assert len(row) == len(HEADER)
            assert row[:3] == ["1", "192.168.254.254", str(maximum)]
            assert row[4:] == ["400.0", "0.0", ""]
            observed.append(int(row[3]))
    assert observed == list(range(maximum - 119, maximum + 1))


def main():
    """Build and parse a ring-wrap fixture without persistent artifacts."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        executable = pathlib.Path(directory) / "fixture"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-pedantic", "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include",
            "-Icomponents/local_management/include",
            "tests/history_csv_fixture.cpp", "-o", str(executable),
        ], cwd=ROOT, check=True)
        verify(subprocess.check_output([str(executable)], timeout=10))
    print("History CSV: PASS (120 rows, 8 pages, missing/zero, capacity)")


if __name__ == "__main__":
    main()
