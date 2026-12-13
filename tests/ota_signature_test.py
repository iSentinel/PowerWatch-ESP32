"""Real OpenSSL Ed25519 verification using ephemeral fixture-only keys."""

import hashlib
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import ota_manifest as manifest  # noqa: E402
import verify_ota_signature as verifier  # noqa: E402

IMAGE = b"synthetic fixture, not firmware"


class SignatureTests(unittest.TestCase):
    """Use fresh temporary private keys, never a production signing key."""

    @classmethod
    def setUpClass(cls):
        """Create one disposable Ed25519 key pair and signature."""
        tmp = tempfile.TemporaryDirectory(prefix="pw-ota-fixture-")
        cls.addClassCleanup(tmp.cleanup)
        cls.root = pathlib.Path(tmp.name)
        cls.key = cls.root / "fixture.pem"
        cls.other = cls.root / "other.pem"
        for key in (cls.key, cls.other):
            subprocess.run(
                ["openssl", "genpkey", "-algorithm", "ED25519", "-out", key],
                check=True,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
        cls.public = cls.public_der(cls.key)
        cls.other_public = cls.public_der(cls.other)
        cls.pin = hashlib.sha256(cls.public).hexdigest()
        cls.value = {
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
            "partition_sha256": "b" * 64,
        }
        cls.raw = manifest.canonical(cls.value)
        cls.signature = cls.sign(
            b"PowerWatch OTA manifest v1\x00" + cls.raw, cls.key
        )

    @staticmethod
    def public_der(key):
        """Export an ephemeral public key in the reviewed format."""
        return subprocess.check_output(
            ["openssl", "pkey", "-in", str(key), "-pubout", "-outform", "DER"]
        )

    @classmethod
    def sign(cls, data, key):
        """Sign a synthetic test fixture with OpenSSL."""
        message = cls.root / "message"
        message.write_bytes(data)
        return subprocess.check_output(
            [
                "openssl",
                "pkeyutl",
                "-sign",
                "-rawin",
                "-inkey",
                str(key),
                "-in",
                str(message),
            ]
        )

    def test_valid(self):
        value = verifier.verify_signature(
            self.raw, self.signature, self.public, self.pin
        )
        self.assertEqual(value, self.value)
        manifest.check_image(value, IMAGE)
        manifest.compatible(value, "b" * 64, "1.2.2", 7)

    def test_mutated_manifest(self):
        raw = manifest.canonical({**self.value, "sequence": 9})
        with self.assertRaisesRegex(
            ValueError, "Signature verification failed"
        ):
            verifier.verify_signature(
                raw, self.signature, self.public, self.pin
            )

    def test_signature_mutation(self):
        changed = bytes([self.signature[0] ^ 1]) + self.signature[1:]
        for signature in (
            changed,
            self.signature[:-1],
            self.signature + b"\x00",
        ):
            with (
                self.subTest(length=len(signature)),
                self.assertRaises(ValueError),
            ):
                verifier.verify_signature(
                    self.raw, signature, self.public, self.pin
                )

    def test_untrusted_key(self):
        with self.assertRaisesRegex(ValueError, "Untrusted"):
            verifier.verify_signature(
                self.raw, self.signature, self.other_public, self.pin
            )
        other_pin = hashlib.sha256(self.other_public).hexdigest()
        with self.assertRaisesRegex(
            ValueError, "Signature verification failed"
        ):
            verifier.verify_signature(
                self.raw, self.signature, self.other_public, other_pin
            )
        signature = self.sign(
            b"PowerWatch OTA manifest v1\x00" + self.raw, self.other
        )
        with self.assertRaisesRegex(
            ValueError, "Signature verification failed"
        ):
            verifier.verify_signature(
                self.raw, signature, self.public, self.pin
            )

    def test_domain_separation(self):
        signature = self.sign(self.raw, self.key)
        with self.assertRaisesRegex(
            ValueError, "Signature verification failed"
        ):
            verifier.verify_signature(
                self.raw, signature, self.public, self.pin
            )

    def test_noncanonical_signed(self):
        raw = b" " + self.raw
        signature = self.sign(
            b"PowerWatch OTA manifest v1\x00" + raw, self.key
        )
        with self.assertRaisesRegex(ValueError, "Noncanonical"):
            verifier.verify_signature(raw, signature, self.public, self.pin)

    def test_malformed_key(self):
        for key in (self.public[:-1], self.public + b"\x00", b"\x00" * 44):
            with (
                self.subTest(length=len(key)),
                self.assertRaisesRegex(ValueError, "Untrusted"),
            ):
                verifier.verify_signature(
                    self.raw,
                    self.signature,
                    key,
                    hashlib.sha256(key).hexdigest(),
                )


if __name__ == "__main__":
    unittest.main(verbosity=2)
