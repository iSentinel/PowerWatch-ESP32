#!/usr/bin/env python3
"""Offline identity gate for a private TLS fixture, not device admission."""
import argparse
import base64
import hashlib
import json
import re
import subprocess
import tempfile
from pathlib import Path

HOST = "powerwatch.invalid"
MAX_PEM = 8192


def certificate(path):
    """Read exactly one PEM certificate, never a private key or bundle."""
    if path.is_symlink() or not path.is_file():
        raise ValueError("regular certificate file required")
    with path.open("rb") as stream:
        data = stream.read(MAX_PEM + 1)
    match = re.fullmatch(
        rb"-----BEGIN CERTIFICATE-----\r?\n([A-Za-z0-9+/=\r\n]+)"
        rb"-----END CERTIFICATE-----\r?\n?", data)
    if len(data) > MAX_PEM or not match:
        raise ValueError("single bounded PEM certificate required")
    der = base64.b64decode(b"".join(match[1].splitlines()), validate=True)
    return data, hashlib.sha256(der).hexdigest()


def openssl(*args):
    """No certificate text or private file paths in diagnostic output."""
    result = subprocess.run(["openssl", *map(str, args)], capture_output=True,
                            timeout=10, check=False)
    if result.returncode:
        raise ValueError("OpenSSL certificate check failed")
    return result.stdout.decode("ascii")


def require_extension(path, name, expected):
    """Use the pinned fixture profile rather than wildcard/name fallback."""
    lines = openssl("x509", "-in", path, "-noout", "-ext", name).splitlines()
    if len(lines) != 2 or lines[1].strip() != expected:
        raise ValueError("fixture certificate extension mismatch")


def verify(root, leaf, expected_root, expected_leaf):
    """Validate exact approved identities and a direct private trust chain."""
    root_pem, root_sha = certificate(root)
    leaf_pem, leaf_sha = certificate(leaf)
    for expected, actual in ((expected_root, root_sha), (expected_leaf, leaf_sha)):
        if not re.fullmatch(r"[a-f0-9]{64}", expected) or expected != actual:
            raise ValueError("independent certificate digest mismatch")
    if root_sha == leaf_sha:
        raise ValueError("distinct CA and leaf required")
    with tempfile.TemporaryDirectory(prefix="pw-fixture-trust-") as directory:
        ca, server = Path(directory) / "ca.pem", Path(directory) / "leaf.pem"
        ca.write_bytes(root_pem)
        server.write_bytes(leaf_pem)
        require_extension(ca, "basicConstraints", "CA:TRUE, pathlen:0")
        require_extension(ca, "keyUsage", "Certificate Sign, CRL Sign")
        require_extension(server, "basicConstraints", "CA:FALSE")
        require_extension(server, "keyUsage", "Digital Signature")
        require_extension(server, "extendedKeyUsage", "TLS Web Server Authentication")
        require_extension(server, "subjectAltName", f"DNS:{HOST}")
        flags = ("-x509_strict", "-check_ss_sig", "-no-CAfile",
                 "-no-CApath", "-no-CAstore", "-trusted", ca)
        openssl("verify", *flags, ca)
        openssl("verify", *flags, "-verify_depth", "0", "-purpose", "sslserver",
                "-verify_hostname", HOST, server)
    return {"host": HOST, "root_der_sha256": root_sha, "leaf_der_sha256": leaf_sha,
            "host_certificate_checks": True, "device_admission": False,
            "physical_acceptance": False}


def main():
    """Read public certificate material only; never connect or change trust."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ca", type=Path)
    parser.add_argument("leaf", type=Path)
    parser.add_argument("--expected-ca-sha256", required=True)
    parser.add_argument("--expected-leaf-sha256", required=True)
    args = parser.parse_args()
    try:
        report = verify(args.ca, args.leaf, args.expected_ca_sha256,
                        args.expected_leaf_sha256)
    except (OSError, ValueError, subprocess.TimeoutExpired):
        parser.exit(1, "Fixture identity: FAIL\n")
    print(json.dumps(report, sort_keys=True))


if __name__ == "__main__":
    main()
