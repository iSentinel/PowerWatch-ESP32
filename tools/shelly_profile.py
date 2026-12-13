"""Offline Shelly Digest profile encoding; no device access."""

import re
import struct
import zlib

from hybrid_profile import private_ip


def encode_shelly(target, realm, password):
    """Return a versioned IP-bound 240-byte credential record."""
    ip = private_ip(target)
    if not re.fullmatch(r"[A-Za-z0-9_+/.=-]{1,96}", realm):
        raise ValueError("Invalid Digest realm")
    secret = password.encode("ascii")
    if not 1 <= len(secret) <= 128 or any(not 32 <= b <= 126 for b in secret):
        raise ValueError("Invalid Digest password")
    body = (
        b"PWSH"
        + bytes((1, len(realm), len(secret), 0))
        + ip
        + realm.encode("ascii").ljust(96, b"\0")
        + secret.ljust(128, b"\0")
    )
    return body + struct.pack("<I", zlib.crc32(body))
