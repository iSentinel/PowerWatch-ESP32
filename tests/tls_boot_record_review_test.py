"""Synthetic PWTB review tests: classification never grants authority."""
import hashlib
import json
import pathlib
import runpy
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
REVIEW = runpy.run_path(str(ROOT / "tools/review_tls_boot_record.py"))["review"]


def record(seq, entropy, generation=7, board=b"\x12"*16):
    raw = b"PWTB\x01\x00\x00\x00" + board + b"\x34"*32
    raw += struct.pack("<QQ", generation, seq) + entropy
    return raw + struct.pack("<I", zlib.crc32(raw))


OLD = record(1, b"\x56"*8)
NEW = record(2, b"\x78"*8)


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


class ReviewTests(unittest.TestCase):
    def check(self, observed, old=OLD, new=NEW):
        result = REVIEW(old, new, observed, digest(old), digest(new))
        self.assertTrue(result["manual_reconciliation_required"])
        for key in ("write_authorized", "retry_authorized", "boot_id_released",
                    "physical_durability_verified"):
            self.assertFalse(result[key])
        return result["observed_state"]

    def test_exact_matches(self):
        self.assertEqual(self.check(OLD), "exact_previous")
        self.assertEqual(self.check(NEW), "exact_proposed")
        self.assertEqual(self.check(record(0, b"\x00"*8), record(0, b"\x00"*8), OLD),
                         "exact_previous")

    def test_unexpected_and_corrupt(self):
        for observed in (record(3, b"\x90"*8), record(2, b"\x90"*8),
                         record(2, b"\x78"*8, generation=8)):
            self.assertEqual(self.check(observed), "unexpected_record")
        for observed in (NEW[:-1], NEW+b"\x00", b"X"+NEW[1:],
                         NEW[:-1]+bytes([NEW[-1]^1]), record(2, b"\x00"*8)):
            self.assertEqual(self.check(observed), "invalid_observation")

    def test_reviewed_transition(self):
        for new in (OLD, record(3, b"\x78"*8), record(2, b"\x56"*8),
                    record(2, b"\x78"*8, generation=8),
                    record(2, b"\x78"*8, board=b"\x98"*16)):
            with self.assertRaises(ValueError):
                self.check(new, new=new)
        with self.assertRaises(ValueError):
            REVIEW(OLD, NEW, NEW, "0"*64, digest(NEW))

    def test_cli(self):
        with tempfile.TemporaryDirectory() as directory:
            paths = [pathlib.Path(directory) / name for name in ("old","new","observed")]
            for path, data in zip(paths, (OLD, NEW, NEW)):
                path.write_bytes(data)
            cmd = [sys.executable, str(ROOT / "tools/review_tls_boot_record.py"),
                   *map(str, paths), "--previous-sha256", digest(OLD),
                   "--proposed-sha256", digest(NEW)]
            result = subprocess.run(cmd, capture_output=True)
            self.assertEqual(result.returncode, 0)
            self.assertFalse(json.loads(result.stdout)["retry_authorized"])
            paths[2].write_bytes(b"x")
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 1)
            paths[2].unlink()
            paths[2].symlink_to(paths[1])
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)


if __name__ == "__main__":
    unittest.main()
