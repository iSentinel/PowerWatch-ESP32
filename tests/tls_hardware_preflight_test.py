"""Synthetic preflight records do not constitute physical evidence."""
import hashlib
import json
import pathlib
import runpy
import unittest

TOOL = runpy.run_path(str(pathlib.Path(__file__).resolve().parents[1] /
                          "tools/review_tls_hardware_preflight.py"))
COMMIT, FIRMWARE, BOARD = "a"*40, "b"*64, "c"*32


def fixture():
    return dict({name: True for name in TOOL["FLAGS"]},
                schema=1, scope="TLS_QA_READ_ONLY_PREFLIGHT",
                commit=COMMIT, firmware_sha256=FIRMWARE, board=BOARD,
                source_state="inactive")


def encode(record):
    return (json.dumps(record, sort_keys=True, separators=(",", ":")) + "\n").encode()


def verify(raw, expected=None):
    return TOOL["verify"](raw, expected or hashlib.sha256(raw).hexdigest(),
                          COMMIT, FIRMWARE, BOARD)


class PreflightTests(unittest.TestCase):
    def assert_no_authority(self, report):
        for field in ("physical_evidence_authenticated", "flash_authorized",
                      "entropy_activation_authorized", "nvs_write_authorized",
                      "tls_session_authorized"):
            self.assertFalse(report[field])
        self.assertTrue(report["manual_review_required"])

    def test_consistent_record_not_authorization(self):
        report = verify(encode(fixture()))
        self.assertTrue(report["reviewed_record_consistent"])
        self.assert_no_authority(report)

    def test_all_negative_flags_and_states(self):
        for name in TOOL["FLAGS"]:
            report = verify(encode(dict(fixture(), **{name: False})))
            self.assertFalse(report["reviewed_record_consistent"])
            self.assert_no_authority(report)
        for state in ("active", "unknown"):
            report = verify(encode(dict(fixture(), source_state=state)))
            self.assertFalse(report["reviewed_record_consistent"])
            self.assert_no_authority(report)

    def test_invalid_fields(self):
        for name, value in (
            ("commit", "d"*40), ("firmware_sha256", "d"*64),
            ("board", "d"*32), ("schema", True), ("scope", "FLASH"),
            ("source_state", "ready"), ("stable_power", 1),
            ("extra", True),
        ):
            with self.subTest(name=name), self.assertRaises(ValueError):
                verify(encode(dict(fixture(), **{name: value})))

    def test_exact_bytes(self):
        raw = encode(fixture())
        for bad in (raw[:-1], raw+b"\n", b" "+raw, b"x"*4097,
                    raw.replace(b'"schema":1', b'"schema":1,"schema":1')):
            with self.assertRaises(ValueError):
                verify(bad)
        with self.assertRaises(ValueError):
            verify(raw, "0"*64)


if __name__ == "__main__":
    unittest.main()
