"""Validate private profile encoding with synthetic data only."""

import pathlib
import struct
import sys
import unittest
import zlib

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from telegram_profile import (  # noqa: E402
    encode_admins,
    encode_telegram,
    parse_admins,
)


class TelegramProvisionTests(unittest.TestCase):
    """Cross-language layout and input restrictions."""

    def test_record(self):
        b = encode_telegram("192.168.1.10", -123, "1:fixture")
        self.assertEqual(len(b), 160)
        self.assertEqual(b[:12], bytes.fromhex("5057544701090000c0a8010a"))
        self.assertEqual(struct.unpack("<qQ", b[12:28]), (-123, 1))
        self.assertEqual(b[28:37], b"1:fixture")
        self.assertEqual(struct.unpack("<I", b[156:]), (zlib.crc32(b[:156]),))

    def test_invalid(self):
        for chat, token in [
            (0, "1:fixture"),
            (1 << 52, "1:fixture"),
            (-123, "01:fixture"),
            (-123, "1:bad/path"),
            (-123, "4503599627370496:fixture"),
            (-123, "1:"),
            (-123, "1:" + "a" * 127),
        ]:
            with self.assertRaises(ValueError):
                encode_telegram("192.168.1.10", chat, token)

    def test_admins(self):
        b = encode_admins([77, 5])
        self.assertEqual(len(b), 44)
        self.assertEqual(b[:8], b"PWTA\x01\x02\x00\x00")
        self.assertEqual(struct.unpack("<4q", b[8:40]), (77, 5, 0, 0))
        self.assertEqual(struct.unpack("<I", b[40:]), (zlib.crc32(b[:40]),))
        self.assertEqual(parse_admins(" 77, 5 "), [77, 5])
        for ids in ([], [1, 2, 3, 4, 5], [7, 7], [0], [-5], [1 << 52]):
            with self.assertRaises(ValueError):
                encode_admins(ids)
        with self.assertRaises(ValueError):
            parse_admins("abc")


if __name__ == "__main__":
    unittest.main(verbosity=2)
