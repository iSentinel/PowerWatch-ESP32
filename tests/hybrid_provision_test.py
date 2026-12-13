"""Synthetic offline profile and combined NVS generator tests."""

import pathlib
import runpy
import struct
import tempfile
import unittest
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
ENCODE = runpy.run_path(str(ROOT / "tools/hybrid_profile.py"))["encode_hybrid"]
TOOL = runpy.run_path(str(ROOT / "tools/provision_wifi.py"))
UUID = "01234567-89ab-cdef-0123-456789abcdef"


class HybridProvisionTests(unittest.TestCase):
    """Verify byte layout, topology flags, and private generation."""

    def test_record(self):
        record = ENCODE("192.168.1.10", "192.168.1.1", UUID, True, True)
        self.assertEqual(len(record), 56)
        self.assertEqual(
            record[:16], bytes.fromhex("5057484301070000c0a8010ac0a80101")
        )
        self.assertEqual(record[16:52], UUID.encode())
        self.assertEqual(
            struct.unpack("<I", record[52:])[0], zlib.crc32(record[:52])
        )
        self.assertEqual(record[5], 7)
        self.assertEqual(ENCODE("10.0.0.1", "10.0.0.2", UUID)[5], 1)

    def test_invalid(self):
        for a, b, uuid in [
            ("192.168.1.1", "192.168.1.1", UUID),
            ("8.8.8.8", "192.168.1.1", UUID),
            ("192.168.1.0", "192.168.1.1", UUID),
            ("192.168.1.255", "192.168.1.1", UUID),
            ("127.0.0.1", "192.168.1.1", UUID),
            ("192.168.1.10", "::1", UUID),
            ("192.168.1.10", "192.168.1.1", UUID + "\n"),
        ]:
            with self.subTest(a=a, b=b), self.assertRaises(ValueError):
                ENCODE(a, b, uuid)

    def test_combined_image(self):
        with tempfile.TemporaryDirectory() as temp:
            root = pathlib.Path(temp)
            generator = root / "fake.py"
            generator.write_text(
                "import csv, pathlib, sys\n"
                "rows=list(csv.reader(open(sys.argv[2])))\n"
                "assert rows[-2][0]=='pw_hybrid'\n"
                "assert rows[-1][3].startswith('50574843')\n"
                "pathlib.Path(sys.argv[3]).write_bytes(bytes(0x6000))\n"
            )
            dest = root / "private"
            wifi = TOOL["encode_profile"]("Fixture", "fake-pass")
            hybrid = ENCODE("192.168.1.10", "192.168.1.1", UUID, True, True)
            TOOL["generate"](generator, dest, wifi, hybrid)
            self.assertEqual(dest.stat().st_mode & 0o777, 0o700)
            self.assertEqual((dest / "nvs.bin").stat().st_mode & 0o777, 0o600)
            self.assertEqual(list(dest.iterdir()), [dest / "nvs.bin"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
