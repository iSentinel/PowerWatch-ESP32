"""Offline candidate manifest tests; no signatures or real images."""

import hashlib
import json
import pathlib
import runpy
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
TOOL = runpy.run_path(str(ROOT / "tools/ota_manifest.py"))
IMAGE = b"synthetic application fixture"
LAYOUT = "b" * 64


class ManifestTests(unittest.TestCase):
    """Verify canonical format, image binding and monotonic release policy."""

    def setUp(self):
        """Start each test from a valid manifest value."""
        self.value = {
            "schema": 1,
            "project": "powerwatch",
            "board": "waveshare_s3_geek",
            "profile": "release",
            "kind": "app-only",
            "version": "1.2.3",
            "sequence": 8,
            "commit": "a" * 40,
            "image_size": len(IMAGE),
            "image_sha256": hashlib.sha256(IMAGE).hexdigest(),
            "partition_sha256": LAYOUT,
        }

    def test_valid(self):
        raw = TOOL["canonical"](self.value)
        self.assertEqual(TOOL["decode"](raw), self.value)
        TOOL["compatible"](self.value, LAYOUT, "1.2.2", 7)
        TOOL["check_image"](self.value, IMAGE)

    def test_fields(self):
        for key in self.value:
            with self.subTest(key=key):
                value = self.value.copy()
                del value[key]
                with self.assertRaises(ValueError):
                    TOOL["canonical"](value)
        with self.assertRaises(ValueError):
            TOOL["canonical"]({**self.value, "offset": 0})

    def test_scope(self):
        for key, value in (
            ("schema", True),
            ("schema", 2),
            ("project", "other"),
            ("board", "other"),
            ("profile", "qa"),
            ("kind", "recovery"),
        ):
            with (
                self.subTest(key=key, value=value),
                self.assertRaises(ValueError),
            ):
                TOOL["canonical"]({**self.value, key: value})

    def test_numeric_bounds(self):
        for key, values in (
            ("sequence", [True, 0, -1, 1 << 64, 1.0]),
            ("image_size", [False, 0, -1, 6291457, 1.0]),
        ):
            for value in values:
                with (
                    self.subTest(key=key, value=value),
                    self.assertRaises(ValueError),
                ):
                    TOOL["canonical"]({**self.value, key: value})

    def test_versions(self):
        for version in (
            "0.0.0",
            "01.2.3",
            "1.2",
            "1.2.3-dev",
            "1.2.3+meta",
            "65536.1.1",
            " 1.2.3",
            123,
        ):
            with self.subTest(version=version), self.assertRaises(ValueError):
                TOOL["canonical"]({**self.value, "version": version})

    def test_hashes(self):
        for key, length in (
            ("commit", 40),
            ("image_sha256", 64),
            ("partition_sha256", 64),
        ):
            for value in (
                "A" * length,
                "0" * length,
                "a" * (length - 1),
                None,
            ):
                with (
                    self.subTest(key=key, value=value),
                    self.assertRaises(ValueError),
                ):
                    TOOL["canonical"]({**self.value, key: value})

    def test_encoding(self):
        raw = TOOL["canonical"](self.value)
        for data in (
            raw[:-1],
            raw + b"\n",
            b" " + raw,
            json.dumps(self.value).encode(),
            raw.replace(b'"schema":1', b'"schema":1,"schema":1'),
            b"\xff",
            b" " * 2049,
            b"",
        ):
            with self.subTest(data=data[:30]), self.assertRaises(ValueError):
                TOOL["decode"](data)

    def test_image(self):
        for image in (IMAGE[:-1], IMAGE + b"x", b"x" * len(IMAGE)):
            with self.assertRaises(ValueError):
                TOOL["check_image"](self.value, image)

    def test_compatibility(self):
        for layout, version, sequence in (
            ("c" * 64, "1.2.2", 7),
            (LAYOUT, "1.2.3", 7),
            (LAYOUT, "2.0.0", 7),
            (LAYOUT, "1.2.2", 8),
            (LAYOUT, "1.2.2", 9),
            (LAYOUT, "1.2.2", True),
            (LAYOUT, "0.1.0-dev", 0),
        ):
            with (
                self.subTest(version=version, sequence=sequence),
                self.assertRaises(ValueError),
            ):
                TOOL["compatible"](self.value, layout, version, sequence)
        TOOL["compatible"](
            {**self.value, "version": "1.10.0"}, LAYOUT, "1.9.9", 7
        )

    def test_bounded_file(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            path = root / "data"
            path.write_bytes(b"abc")
            self.assertEqual(TOOL["read_bounded"](path, 3), b"abc")
            with self.assertRaises(ValueError):
                TOOL["read_bounded"](path, 2)
            link = root / "link"
            link.symlink_to(path)
            with self.assertRaises(ValueError):
                TOOL["read_bounded"](link, 3)


if __name__ == "__main__":
    unittest.main(verbosity=2)
