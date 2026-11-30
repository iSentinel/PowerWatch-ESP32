"""Negative and positive fixture tests for the QA artifact verifier."""
import hashlib
import json
import pathlib
import runpy
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
TOOL = runpy.run_path(str(ROOT / "tools/verify_qa_firmware.py"))
COMMIT = "a" * 40


class ArtifactTests(unittest.TestCase):
    """Reject corrupted, incomplete, or wrongly labeled firmware bundles."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = pathlib.Path(tmp.name)
        for name, _ in TOOL["EXPECTED"].values():
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b"test")
        (self.root / "SOURCE_COMMIT").write_text(COMMIT + "\n")
        self.args = {
            "extra_esptool_args": {"chip": "esp32s3"},
            "flash_settings": {"flash_size": "16MB"},
            "flash_files": {
                hex(offset): name
                for offset, (name, _) in TOOL["EXPECTED"].items()
            },
        }
        self.write_args()

    def write_manifest(self):
        lines = [
            f"{hashlib.sha256((self.root / name).read_bytes()).hexdigest()}  {name}"
            for name in sorted(TOOL["NAMES"])
        ]
        (self.root / "SHA256SUMS").write_text("\n".join(lines) + "\n")

    def write_args(self):
        (self.root / "flasher_args.json").write_text(json.dumps(self.args))
        self.write_manifest()

    def test_valid(self):
        TOOL["verify"](self.root, COMMIT)

    def test_modified_binary(self):
        (self.root / "powerwatch.bin").write_bytes(b"wrong")
        with self.assertRaisesRegex(ValueError, "SHA256 mismatch"):
            TOOL["verify"](self.root, COMMIT)

    def test_wrong_commit(self):
        with self.assertRaisesRegex(ValueError, "Source commit mismatch"):
            TOOL["verify"](self.root, "b" * 40)

    def test_wrong_offset(self):
        self.args["flash_files"]["0x30000"] = self.args["flash_files"].pop("0x20000")
        self.write_args()
        with self.assertRaisesRegex(ValueError, "layout mismatch"):
            TOOL["verify"](self.root, COMMIT)

    def test_wrong_chip(self):
        self.args["extra_esptool_args"]["chip"] = "esp32"
        self.write_args()
        with self.assertRaisesRegex(ValueError, "Wrong target"):
            TOOL["verify"](self.root, COMMIT)

    def test_missing_manifest_entry(self):
        p = self.root / "SHA256SUMS"
        p.write_text("\n".join(p.read_text().splitlines()[:-1]) + "\n")
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            TOOL["verify"](self.root, COMMIT)

    def test_symlink(self):
        path = self.root / "powerwatch.bin"
        path.unlink()
        path.symlink_to("ota_data_initial.bin")
        with self.assertRaisesRegex(ValueError, "Symlink"):
            TOOL["verify"](self.root, COMMIT)


if __name__ == "__main__":
    unittest.main(verbosity=2)
