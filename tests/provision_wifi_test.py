"""Test byte compatibility and private output constraints using fake
credentials.
"""

import pathlib
import runpy
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
TOOL = runpy.run_path(str(ROOT / "tools/provision_wifi.py"))


class ProvisionTests(unittest.TestCase):
    """Check Wi-Fi profile encoding and private image output."""

    def test_record(self):
        value = TOOL["encode_profile"]("Example", "fake-pass")
        self.assertEqual(len(value), 99)
        self.assertEqual(value[:4], bytes([1, 1, 7, 9]))
        self.assertEqual(value[4:36], b"Example".ljust(32, b"\0"))
        self.assertEqual(value[36:], b"fake-pass".ljust(63, b"\0"))

    def test_invalid(self):
        for ssid, password in [
            ("", "fake-pass"),
            ("a" * 33, "fake-pass"),
            ("a\0b", "fake-pass"),
            ("a", "short"),
            ("a", "a" * 64),
            ("a", "abcdé1234"),
        ]:
            with self.subTest(ssid=ssid), self.assertRaises(ValueError):
                TOOL["encode_profile"](ssid, password)

    def test_no_overwrite(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            generator = root / "fake.py"
            generator.touch()
            with self.assertRaises(FileExistsError):
                TOOL["generate"](generator, root, b"fixture")

    def test_failure_cleanup(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            generator = root / "fake.py"
            generator.write_text(
                "import pathlib, sys\n"
                "pathlib.Path(sys.argv[3]).write_bytes(b'partial')\n"
                "sys.exit(1)\n"
            )
            dest = root / "out"
            with self.assertRaises(ValueError):
                TOOL["generate"](generator, dest, b"fixture")
            self.assertFalse(dest.exists())
            self.assertTrue(generator.exists())

    def test_private_output(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            generator = root / "fake.py"
            generator.write_text(
                "import pathlib, sys\n"
                "pathlib.Path(sys.argv[3]).write_bytes(bytes(0x6000))\n"
            )
            dest = root / "out"
            TOOL["generate"](
                generator, dest, TOOL["encode_profile"]("Example", "fake-pass")
            )
            self.assertEqual(dest.stat().st_mode & 0o777, 0o700)
            self.assertEqual((dest / "nvs.bin").stat().st_mode & 0o777, 0o600)
            self.assertEqual(list(dest.iterdir()), [dest / "nvs.bin"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
