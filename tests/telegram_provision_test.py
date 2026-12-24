"""Validate private profile encoding with synthetic data only."""

import pathlib
import struct
import sys
import unittest
import zlib

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from telegram_profile import encode_telegram  # noqa: E402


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


if __name__ == "__main__":
    unittest.main(verbosity=2)
