"""Synthetic canary scanner tests without private data or networking."""

import base64
import json
import pathlib
import runpy
import subprocess
import sys
import tempfile
import unittest
from urllib.parse import quote_from_bytes

ROOT = pathlib.Path(__file__).resolve().parents[1]
TOOL = runpy.run_path(str(ROOT / "tools/review_log_canaries.py"))
CANARY = b"PWQA:synthetic/secret+123"
SECOND = b"PWQA-other-canary-456"


class CanaryTests(unittest.TestCase):
    def test_raw_encoded_and_counts(self):
        full = b"".join(b"%%%02x" % byte for byte in CANARY)
        for encoded in (CANARY, quote_from_bytes(CANARY, safe="").encode(),
                        full, base64.b64encode(CANARY),
                        base64.urlsafe_b64encode(CANARY).rstrip(b"="),
                        CANARY.replace(b"/", b"\\/")):
            with self.subTest(encoding=len(encoded)):
                result = TOOL["inspect"](b"prefix " + encoded + encoded,
                                         [CANARY, SECOND])
                self.assertEqual(result["matching_canaries"], 1)
                self.assertFalse(result["complete_redaction_proven"])

    def test_clean_not_attestation(self):
        result = TOOL["inspect"](b"numeric status=200", [CANARY, SECOND])
        self.assertEqual(result["matching_canaries"], 0)
        self.assertFalse(result["physical_acceptance"])

    def test_input_validation(self):
        for data in (b"", b"short", CANARY + b"\n" + CANARY,
                     CANARY + b"\n\n" + SECOND, b"x" * 129, b"x" * 12 + b"\x00"):
            with self.subTest(length=len(data)), self.assertRaises(ValueError):
                TOOL["parse_canaries"](data)

    def test_cli_no_disclosure(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            log, values = root / "log", root / "values"
            values.write_bytes(CANARY + b"\n" + SECOND + b"\n")
            command = [sys.executable, str(ROOT / "tools/review_log_canaries.py"),
                       str(log), "--canaries-file", str(values)]
            for data, expected in ((b"status=200", 0), (CANARY, 1),
                                   (b"", 2), (b"x" * (4 * 1024 * 1024 + 1), 2)):
                log.write_bytes(data)
                result = subprocess.run(command, capture_output=True)
                self.assertEqual(result.returncode, expected)
                self.assertNotIn(CANARY, result.stdout + result.stderr)
                self.assertNotIn(SECOND, result.stdout + result.stderr)
                if expected < 2:
                    self.assertFalse(json.loads(result.stdout)["physical_acceptance"])
            log.unlink()
            log.symlink_to(values)
            self.assertEqual(subprocess.run(command, capture_output=True).returncode, 2)


if __name__ == "__main__":
    unittest.main()
