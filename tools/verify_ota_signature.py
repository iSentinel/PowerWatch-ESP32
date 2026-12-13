#!/usr/bin/env python3
"""Inspect an app-only manifest signature against an independently pinned
key.
"""

import argparse
import hashlib
import pathlib
import subprocess
import tempfile

import ota_manifest as manifest

DOMAIN = b"PowerWatch OTA manifest v1\x00"
ED25519_SPKI = bytes.fromhex("302a300506032b6570032100")


def check_key(public_key, trusted_key_sha256):
    """Accept only an Ed25519 DER key whose SHA256 matches the pin."""
    if (
        len(public_key) != 44
        or not public_key.startswith(ED25519_SPKI)
        or not manifest.digest(trusted_key_sha256, 64)
        or hashlib.sha256(public_key).hexdigest() != trusted_key_sha256
    ):
        raise ValueError("Untrusted or malformed release key")


def openssl_verify(message, signature, public_key):
    """Return True if OpenSSL accepts the Ed25519 signature."""
    with tempfile.TemporaryDirectory(prefix="pw-ota-signature-") as directory:
        root = pathlib.Path(directory)
        key, sig, data = (root / n for n in ("key.der", "sig", "message"))
        key.write_bytes(public_key)
        sig.write_bytes(signature)
        data.write_bytes(message)
        result = subprocess.run(
            [
                *("openssl", "pkeyutl", "-verify", "-pubin"),
                *("-keyform", "DER", "-inkey", str(key)),
                *("-rawin", "-in", str(data), "-sigfile", str(sig)),
            ],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            timeout=10,
            check=False,
        )
    return result.returncode == 0


def verify_signature(raw, signature, public_key, trusted_key_sha256):
    """Verify exact canonical bytes with a pinned Ed25519 DER public key."""
    value = manifest.decode(raw)
    check_key(public_key, trusted_key_sha256)
    if len(signature) != 64:
        raise ValueError("Invalid Ed25519 signature length")
    if not openssl_verify(DOMAIN + raw, signature, public_key):
        raise ValueError("Signature verification failed")
    return value


def main():
    """Check local files only; never select, write or boot a firmware image."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=pathlib.Path)
    parser.add_argument("signature", type=pathlib.Path)
    parser.add_argument("public_key", type=pathlib.Path)
    parser.add_argument("image", type=pathlib.Path)
    parser.add_argument("--trusted-key-sha256", required=True)
    parser.add_argument("--partition-sha256", required=True)
    parser.add_argument("--installed-version", required=True)
    parser.add_argument("--installed-sequence", type=int, required=True)
    args = parser.parse_args()
    try:
        value = verify_signature(
            manifest.read_bounded(args.manifest, manifest.MAX_MANIFEST),
            manifest.read_bounded(args.signature, 64),
            manifest.read_bounded(args.public_key, 44),
            args.trusted_key_sha256,
        )
        manifest.compatible(
            value,
            args.partition_sha256,
            args.installed_version,
            args.installed_sequence,
        )
        manifest.check_image(
            value, manifest.read_bounded(args.image, manifest.MAX_IMAGE)
        )
    except (
        OSError,
        ValueError,
        RecursionError,
        subprocess.TimeoutExpired,
    ) as exc:
        parser.exit(1, f"OTA signature inspection: FAIL: {exc}\n")
    print(
        "OTA signature inspection: PASS (caller-supplied trust anchor; no "
        "installation)"
    )


if __name__ == "__main__":
    main()
