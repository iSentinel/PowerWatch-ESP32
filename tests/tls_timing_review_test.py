"""Synthetic numeric evidence tests; no hardware or credentials."""
import pathlib
import runpy
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
REVIEW = runpy.run_path(str(ROOT / "tools/review_tls_timing.py"))["review"]
GOOD = "TLS timing ms: setup=1 connect=2 handshake_and_tls_release=50 outer_cleanup=0 total=53"
LIMIT = "TLS timing ms: setup=1 connect=9999 handshake_and_tls_release=0 outer_cleanup=0 total=10000"


class TimingTests(unittest.TestCase):
    def test_boundary_and_count(self):
        report = REVIEW(GOOD + "\n" + LIMIT, 2, 1)
        self.assertTrue(report["timing_review_passed"])
        self.assertEqual(report["max_total_ms"], 10000)
        self.assertFalse(report["physical_acceptance"])
        self.assertFalse(REVIEW(GOOD, 2, 0)["timing_review_passed"])
        self.assertFalse(REVIEW(LIMIT, 1, 0)["timing_review_passed"])

    def test_malformed_and_mismatched(self):
        for line in (GOOD.replace("total=53", "total=54"),
                     GOOD.replace("setup=1", "setup=-1"),
                     GOOD + " extra", "prefix " + GOOD,
                     GOOD.replace("setup=1", "setup=9999999999999")):
            with self.subTest(line=line):
                self.assertEqual(REVIEW(line, 1, 0)["malformed_samples"], 1)

    def test_no_implicit_attestation(self):
        self.assertFalse(REVIEW("unrelated log", 1, 0)["timing_review_passed"])
        self.assertFalse(REVIEW(GOOD + "\n" + GOOD, 1, 0)["timing_review_passed"])

    def test_cli(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "log"
            command = [sys.executable, str(ROOT / "tools/review_tls_timing.py"),
                       str(path), "--expected-samples", "1",
                       "--expected-budget-exceeded", "0"]
            for data, code in ((GOOD.encode(), 0), (LIMIT.encode(), 1),
                               (b"", 2), (b"\xff", 2)):
                path.write_bytes(data)
                result = subprocess.run(command, capture_output=True)
                self.assertEqual(result.returncode, code)
                self.assertNotIn(GOOD.encode(), result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
