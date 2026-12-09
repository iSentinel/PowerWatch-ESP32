"""Synthetic passive serial markers; not evidence of device execution."""
import hashlib
import json
import pathlib
import runpy
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
REVIEW = runpy.run_path(str(ROOT / "tools/review_tls_passive_log.py"))["review"]
MARKER = b"I (123) pw_tls_ro: TLS read-only diagnostic: source=inactive; no activation"
UNKNOWN = MARKER.replace(b"inactive", b"unknown")


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


class PassiveLogTests(unittest.TestCase):
    def test_valid_markers(self):
        for marker in (MARKER, UNKNOWN):
            for raw in (marker+b"\n", b"Boot log\r\n"+marker+b"\r\n",
                        b"\x1b[0;32m"+marker+b"\x1b[0m\n"):
                report = REVIEW(raw, digest(raw))
                self.assertEqual(report["source_state"],
                                 "inactive" if marker == MARKER else "unknown")
                self.assertTrue(report["manual_review_required"])
                for field in ("physical_evidence_authenticated", "isolation_verified",
                              "flash_authorized", "entropy_activation_authorized",
                              "nvs_write_authorized", "tls_session_authorized"):
                    self.assertFalse(report[field])

    def test_bad_markers(self):
        for raw in (b"", b"unrelated\n", MARKER+b"\n"+MARKER,
                    MARKER+b"\n"+UNKNOWN, MARKER.replace(b"inactive", b"active"),
                    MARKER.replace(b"I (123)", b"W (123)"),
                    MARKER.replace(b"123", b"-1"), MARKER+b" extra",
                    MARKER+b"\nTLS read-only diagnostic: malformed",
                    b"\xff"+MARKER, b"x"*(4*1024*1024+1)):
            with self.subTest(size=len(raw)), self.assertRaises(ValueError):
                REVIEW(raw, digest(raw))
        with self.assertRaises(ValueError):
            REVIEW(MARKER, "0"*64)

    def test_cli(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "capture.log"
            for raw, code in ((MARKER, 0), (UNKNOWN, 1), (MARKER+b"\n"+MARKER, 2)):
                path.write_bytes(raw)
                cmd = [sys.executable, str(ROOT / "tools/review_tls_passive_log.py"),
                       str(path), "--expected-sha256", digest(raw)]
                result = subprocess.run(cmd, capture_output=True)
                self.assertEqual(result.returncode, code)
                if code != 2:
                    self.assertFalse(json.loads(result.stdout)["tls_session_authorized"])
            path.unlink()
            path.symlink_to(ROOT / "ROADMAP.md")
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)


if __name__ == "__main__":
    unittest.main()
