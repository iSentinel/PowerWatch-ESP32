"""Negative and positive fixture tests for the QA artifact verifier."""
import hashlib
import json
import pathlib
import runpy
import struct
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
        self.ota = self.root / "ota_data_initial.bin"
        self.ota.write_bytes(b"\xff" * 8192)
        self.partition = self.root / "partition_table/partition-table.bin"
        # Independent literal fixture, not constructed from verifier constants.
        records = (
            (1, 2, 36864, 24576, b"nvs"),
            (1, 0, 61440, 8192, b"otadata"),
            (1, 1, 69632, 4096, b"phy_init"),
            (0, 16, 131072, 6291456, b"ota_0"),
            (0, 17, 6422528, 6291456, b"ota_1"),
            (1, 3, 12713984, 131072, b"coredump"),
        )
        self.entries = b"".join(struct.pack("<HBBII16sI", 0x50aa,
                                            *entry, 0) for entry in records)
        self.write_partition(self.entries)
        (self.root / "SOURCE_COMMIT").write_text(COMMIT + "\n")
        self.args = {
            "extra_esptool_args": {"chip": "esp32s3"},
            "flash_settings": {
                "flash_mode": "dio", "flash_size": "16MB", "flash_freq": "80m"
            },
            "write_flash_args": [
                "--flash_mode", "dio", "--flash_size", "16MB", "--flash_freq", "80m"
            ],
            "flash_files": {
                hex(offset): name
                for offset, (name, _) in TOOL["EXPECTED"].items()
            },
        }
        self.write_args()

    def write_partition(self, entries):
        """Recalculate legacy format MD5, not a security signature."""
        marker = bytes.fromhex("ebeb" + "ff" * 14)
        data = entries + marker + hashlib.md5(
            entries, usedforsecurity=False).digest()
        self.partition.write_bytes(data.ljust(3072, b"\xff"))

    def write_manifest(self, names=None):
        lines = [
            f"{hashlib.sha256((self.root / name).read_bytes()).hexdigest()}  {name}"
            for name in sorted(TOOL["NAMES"] if names is None else names)
        ]
        (self.root / "SHA256SUMS").write_text("\n".join(lines) + "\n")

    def write_args(self):
        (self.root / "flasher_args.json").write_text(json.dumps(self.args))
        self.write_manifest()

    def cardless_fixture(self):
        """Build a synthetic profile independent of verifier constants."""
        (self.root / "BUILD_PROFILE").write_text("cardless-local\n")
        config = ['CONFIG_IDF_TARGET="esp32s3"',
                  "CONFIG_POWERWATCH_LOCAL_HYBRID=y"]
        for name in ("HISTORY_LIVE", "HISTORY_QA", "SD_PROBE", "SCHEDULE_PREVIEW",
                     "LOCAL_MANAGEMENT_QA", "HA_QA", "ESPNOW_QA", "TLS_FIXTURE_QA", "TLS_READ_ONLY_QA"):
            config.append(f"# CONFIG_POWERWATCH_{name} is not set")
        path = self.root / "sdkconfig"
        path.write_text("\n".join(config) + "\n")
        self.write_manifest(TOOL["CARDLESS_NAMES"])
        return path

    def test_cardless_valid_and_profile_confusion(self):
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            TOOL["verify"](self.root, COMMIT, "cardless-local")
        self.cardless_fixture()
        TOOL["verify"](self.root, COMMIT, "cardless-local")
        with self.assertRaisesRegex(ValueError, "Unexpected"):
            TOOL["verify"](self.root, COMMIT)
        (self.root / "BUILD_PROFILE").write_text("foundation\n")
        self.write_manifest(TOOL["CARDLESS_NAMES"])
        with self.assertRaisesRegex(ValueError, "Build profile"):
            TOOL["verify"](self.root, COMMIT, "cardless-local")

    def test_cardless_config_tamper_and_semantics(self):
        path = self.cardless_fixture()
        original = path.read_text()
        path.write_text(original + "# changed\n")
        with self.assertRaisesRegex(ValueError, "SHA256 mismatch"):
            TOOL["verify"](self.root, COMMIT, "cardless-local")
        for changed in (
            original.replace("# CONFIG_POWERWATCH_HISTORY_LIVE is not set",
                             "CONFIG_POWERWATCH_HISTORY_LIVE=y"),
            original.replace("# CONFIG_POWERWATCH_SD_PROBE is not set",
                             "CONFIG_POWERWATCH_SD_PROBE=y"),
            original + "CONFIG_POWERWATCH_LOCAL_HYBRID=y\n",
            original + "CONFIG_POWERWATCH_OTHER=y\n",
            original.replace("# CONFIG_POWERWATCH_TLS_FIXTURE_QA is not set",
                             "CONFIG_POWERWATCH_TLS_FIXTURE_QA=y"),
            original.replace("CONFIG_POWERWATCH_LOCAL_HYBRID=y\n", ""),
        ):
            with self.subTest(changed=changed):
                path.write_text(changed)
                self.write_manifest(TOOL["CARDLESS_NAMES"])
                with self.assertRaisesRegex(ValueError, "effective configuration"):
                    TOOL["verify"](self.root, COMMIT, "cardless-local")
        path.write_text(original.replace("esp32s3", "esp32"))
        self.write_manifest(TOOL["CARDLESS_NAMES"])
        with self.assertRaisesRegex(ValueError, "Cardless target"):
            TOOL["verify"](self.root, COMMIT, "cardless-local")

    def test_cardless_metadata_symlink(self):
        path = self.cardless_fixture()
        path.unlink()
        path.symlink_to("BUILD_PROFILE")
        with self.assertRaisesRegex(ValueError, "Symlink"):
            TOOL["verify"](self.root, COMMIT, "cardless-local")

    def test_independent_manifest_binding(self):
        for profile in ("foundation", "cardless-local"):
            with self.subTest(profile=profile):
                names = TOOL["NAMES"]
                if profile == "cardless-local":
                    self.cardless_fixture()
                    names = TOOL["CARDLESS_NAMES"]
                manifest = self.root / "SHA256SUMS"
                trusted = hashlib.sha256(manifest.read_bytes()).hexdigest()
                TOOL["verify"](self.root, COMMIT, profile, trusted)
                (self.root / "powerwatch.bin").write_bytes(
                    profile.encode() + b"-modified")
                self.write_manifest(names)
                TOOL["verify"](self.root, COMMIT, profile)
                with self.assertRaisesRegex(ValueError, "Independent manifest"):
                    TOOL["verify"](self.root, COMMIT, profile, trusted)
                for invalid in ("", "a" * 63, "A" * 64, "g" * 64):
                    with self.assertRaisesRegex(ValueError, "64 lowercase hex"):
                        TOOL["verify"](self.root, COMMIT, profile, invalid)

    def test_independent_manifest_cli(self):
        import subprocess
        import sys

        self.cardless_fixture()
        digest = hashlib.sha256((self.root / "SHA256SUMS").read_bytes()).hexdigest()
        command = [sys.executable, str(ROOT / "tools/verify_qa_firmware.py"),
                   str(self.root), "--commit", COMMIT, "--profile", "cardless-local",
                   "--expected-manifest-sha256"]
        for value, expected in ((digest, 0), ("0" * 64, 1), ("bad", 1)):
            result = subprocess.run(command + [value], capture_output=True, text=True)
            self.assertEqual(result.returncode, expected)
            self.assertEqual("Independent manifest SHA256: MATCH" in result.stdout,
                             expected == 0)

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

    def test_partition_layout_with_recomputed_hashes(self):
        """Outer SHA and inner MD5 cannot excuse an incompatible table."""
        for offset in (0, 2, 3, 4, 8, 12, 28, 3 * 32 + 4,
                       4 * 32 + 8, 5 * 32 + 28):
            with self.subTest(offset=offset):
                data = bytearray(self.entries)
                data[offset] ^= 1
                self.write_partition(data)
                self.write_manifest()
                with self.assertRaisesRegex(ValueError, "Partition record"):
                    TOOL["verify"](self.root, COMMIT)

    def test_partition_digest_and_padding(self):
        original = self.partition.read_bytes()
        for offset, message in ((192, "MD5"), (208, "MD5"),
                                (224, "padding"), (3071, "padding")):
            with self.subTest(offset=offset):
                data = bytearray(original)
                data[offset] ^= 1
                self.partition.write_bytes(data)
                self.write_manifest()
                with self.assertRaisesRegex(ValueError, message):
                    TOOL["verify"](self.root, COMMIT)

    def test_partition_length(self):
        for size in (32, 3071, 3073, 4096):
            with self.subTest(size=size):
                self.partition.write_bytes(b"\xff" * size)
                self.write_manifest()
                with self.assertRaisesRegex(ValueError, "Partition table length"):
                    TOOL["verify"](self.root, COMMIT)

    def test_initial_ota_metadata(self):
        for data in (b"\xff" * 8191, b"\xff" * 8193,
                     b"\x00" + b"\xff" * 8191,
                     b"\xff" * 4096 + b"\x00" + b"\xff" * 4095):
            with self.subTest(length=len(data), prefix=data[:1]):
                self.ota.write_bytes(data)
                self.write_manifest()
                with self.assertRaisesRegex(ValueError, "Invalid binary size|Initial OTA"):
                    TOOL["verify"](self.root, COMMIT)

    def test_flash_settings(self):
        original = self.args["flash_settings"].copy()
        for key, value in (("flash_mode", "qio"), ("flash_size", "8MB"),
                           ("flash_freq", "40m")):
            with self.subTest(key=key):
                self.args["flash_settings"] = {**original, key: value}
                self.write_args()
                with self.assertRaisesRegex(ValueError, "Wrong flash settings"):
                    TOOL["verify"](self.root, COMMIT)
        self.args["flash_settings"] = original
        self.args["write_flash_args"].append("--erase-all")
        self.write_args()
        with self.assertRaisesRegex(ValueError, "Wrong write_flash_args"):
            TOOL["verify"](self.root, COMMIT)

    def test_duplicate_json_keys(self):
        path = self.root / "flasher_args.json"
        original = path.read_text()
        path.write_text(original.replace('"chip": "esp32s3"',
                                         '"chip": "esp32", "chip": "esp32s3"'))
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "Duplicate JSON key"):
            TOOL["verify"](self.root, COMMIT)

    def test_symlink(self):
        path = self.root / "powerwatch.bin"
        path.unlink()
        path.symlink_to("ota_data_initial.bin")
        with self.assertRaisesRegex(ValueError, "Symlink"):
            TOOL["verify"](self.root, COMMIT)


if __name__ == "__main__":
    unittest.main(verbosity=2)
