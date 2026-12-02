#!/usr/bin/env python3
"""Inspect the proposed P-256/SHA-256 v2 signature profile offline."""
import argparse
import hashlib
import pathlib
import subprocess
import tempfile

import ota_manifest as manifest

DOMAIN = b"PowerWatch OTA manifest P256 v2\x00"
P256_SPKI = bytes.fromhex("3059301306072a8648ce3d020106082a8648ce3d03010703420004")
ORDER = int("ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551", 16)


def signature_integer(data, offset):
    """Read one minimally encoded positive DER integer in the curve range."""
    if offset + 2 > len(data) or data[offset] != 2:
        raise ValueError("Invalid DER integer")
    size = data[offset + 1]
    start, end = offset + 2, offset + 2 + size
    if not 1 <= size <= 33 or end > len(data):
        raise ValueError("Invalid DER integer length")
    value = data[start:end]
    if value[0] & 128 or (size > 1 and value[0] == 0 and not value[1] & 128):
        raise ValueError("Noncanonical DER integer")
    if not 1 <= int.from_bytes(value, "big") < ORDER:
        raise ValueError("Signature scalar out of range")
    return end


def check_encoding(signature):
    """Require exactly two canonical DER integers, with no trailing bytes."""
    if (not 8 <= len(signature) <= 72 or signature[0] != 48
            or signature[1] != len(signature) - 2):
        raise ValueError("Invalid P-256 DER signature")
    end = signature_integer(signature, signature_integer(signature, 2))
    if end != len(signature):
        raise ValueError("Trailing signature bytes")


def verify_signature(raw, signature, public_key, trusted_key_sha256):
    """Check canonical manifest, exact curve SPKI, independent pin and signature."""
    value = manifest.decode(raw)
    if (len(public_key) != 91 or not public_key.startswith(P256_SPKI)
            or not manifest.digest(trusted_key_sha256, 64)
            or hashlib.sha256(public_key).hexdigest() != trusted_key_sha256):
        raise ValueError("Untrusted or malformed P-256 key")
    check_encoding(signature)
    with tempfile.TemporaryDirectory(prefix="pw-ota-p256-") as directory:
        root = pathlib.Path(directory)
        key, sig, message = (root / name for name in ("key", "sig", "message"))
        key.write_bytes(public_key)
        sig.write_bytes(signature)
        message.write_bytes(DOMAIN + raw)
        result = subprocess.run([
            "openssl", "dgst", "-sha256", "-keyform", "DER",
            "-verify", str(key), "-signature", str(sig), str(message),
        ], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
            timeout=10, check=False)
    if result.returncode != 0:
        raise ValueError("Signature verification failed")
    return value


def main():
    """Inspect v2 explicitly; no fallback, signing, network or device access."""
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("manifest", "signature", "public_key", "image"):
        parser.add_argument(name, type=pathlib.Path)
    parser.add_argument("--trusted-key-sha256", required=True)
    parser.add_argument("--partition-sha256", required=True)
    parser.add_argument("--installed-version", required=True)
    parser.add_argument("--installed-sequence", required=True, type=int)
    args = parser.parse_args()
    try:
        value = verify_signature(
            manifest.read_bounded(args.manifest, manifest.MAX_MANIFEST),
            manifest.read_bounded(args.signature, 72),
            manifest.read_bounded(args.public_key, 91),
            args.trusted_key_sha256)
        manifest.compatible(value, args.partition_sha256,
                            args.installed_version, args.installed_sequence)
        manifest.check_image(value, manifest.read_bounded(args.image, manifest.MAX_IMAGE))
    except (OSError, ValueError, RecursionError, subprocess.TimeoutExpired) as exc:
        parser.exit(1, f"OTA P-256 v2 inspection: FAIL: {exc}\n")
    print("OTA P-256 v2 inspection: PASS (offline candidate only; no installation)")


if __name__ == "__main__":
    main()
