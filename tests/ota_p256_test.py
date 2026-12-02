"""Independent OpenSSL fixtures for the proposed explicit P-256 v2 profile."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
import ota_manifest as manifest
import verify_ota_p256 as verifier
import verify_ota_signature as legacy

IMAGE = b"synthetic app"
DOMAIN = b"PowerWatch OTA manifest P256 v2\x00"


class P256Tests(unittest.TestCase):
    """Use only ephemeral, fixture-only keys."""
    @classmethod
    def setUpClass(cls):
        temp = tempfile.TemporaryDirectory(prefix="pw-p256-fixture-")
        cls.addClassCleanup(temp.cleanup)
        cls.root = pathlib.Path(temp.name)
        cls.key = cls.root / "key.pem"
        cls.other = cls.root / "other.pem"
        cls.wrong_curve = cls.root / "wrong.pem"
        for path, curve in ((cls.key, "prime256v1"), (cls.other, "prime256v1"),
                            (cls.wrong_curve, "secp256k1")):
            subprocess.run(["openssl", "genpkey", "-algorithm", "EC",
                            "-pkeyopt", "ec_paramgen_curve:" + curve,
                            "-out", str(path)], check=True)
        cls.public = cls.der(cls.key)
        cls.pin = hashlib.sha256(cls.public).hexdigest()
        cls.value = {
            "schema": 1, "project": "powerwatch", "board": "waveshare_s3_geek",
            "profile": "release", "kind": "app-only", "version": "1.2.3",
            "sequence": 8, "commit": "a" * 40, "image_size": len(IMAGE),
            "image_sha256": hashlib.sha256(IMAGE).hexdigest(),
            "partition_sha256": "b" * 64,
        }
        cls.raw = manifest.canonical(cls.value)
        cls.sig = cls.sign(DOMAIN + cls.raw, cls.key)

    @staticmethod
    def der(key):
        return subprocess.check_output(["openssl", "pkey", "-in", str(key),
                                        "-pubout", "-outform", "DER"])

    @classmethod
    def sign(cls, message, key):
        return subprocess.check_output(["openssl", "dgst", "-sha256", "-sign",
                                        str(key)], input=message)

    def test_valid(self):
        self.assertEqual(verifier.verify_signature(
            self.raw, self.sig, self.public, self.pin), self.value)

    def test_mutation(self):
        raw = manifest.canonical({**self.value, "sequence": 9})
        for data, sig in ((raw, self.sig), (self.raw, self.sig[:-1]),
                          (self.raw, self.sig + b"\x00"),
                          (self.raw, self.sig[:-1] + bytes([self.sig[-1] ^ 1]))):
            with self.assertRaises(ValueError):
                verifier.verify_signature(data, sig, self.public, self.pin)

    def test_wrong_key(self):
        other = self.der(self.other)
        for pin in (self.pin, hashlib.sha256(other).hexdigest()):
            with self.assertRaises(ValueError):
                verifier.verify_signature(self.raw, self.sig, other, pin)

    def test_wrong_curve(self):
        key = self.der(self.wrong_curve)
        sig = self.sign(DOMAIN + self.raw, self.wrong_curve)
        with self.assertRaises(ValueError):
            verifier.verify_signature(self.raw, sig, key, hashlib.sha256(key).hexdigest())

    def test_domain(self):
        for domain in (b"", legacy.DOMAIN):
            sig = self.sign(domain + self.raw, self.key)
            with self.assertRaises(ValueError):
                verifier.verify_signature(self.raw, sig, self.public, self.pin)
        with self.assertRaises(ValueError):
            legacy.verify_signature(self.raw, self.sig, self.public, self.pin)

    def test_noncanonical_manifest(self):
        raw = b" " + self.raw
        with self.assertRaises(ValueError):
            verifier.verify_signature(raw, self.sign(DOMAIN + raw, self.key),
                                      self.public, self.pin)

    def test_invalid_der(self):
        for data in ("3006020100020101", "300702020001020101",
                     "3006020180020101", "3006020101020100",
                     "300602010102010101", "308106020101020101"):
            with self.subTest(data=data), self.assertRaises(ValueError):
                verifier.check_encoding(bytes.fromhex(data))

    def test_curve_order_bound(self):
        scalar = b"\x00" + verifier.ORDER.to_bytes(32, "big")
        body = bytes([2, len(scalar)]) + scalar + b"\x02\x01\x01"
        with self.assertRaises(ValueError):
            verifier.check_encoding(bytes([48, len(body)]) + body)

    def test_invalid_key_shape(self):
        for key in (self.public[:-1], self.public + b"\x00", b"\x00" * 91):
            with self.assertRaises(ValueError):
                verifier.verify_signature(self.raw, self.sig, key,
                                          hashlib.sha256(key).hexdigest())


if __name__ == "__main__":
    unittest.main(verbosity=2)
