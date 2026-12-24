"""Offline binary Hybrid Monitor profile encoder, no network access."""

import ipaddress
import re
import struct
import zlib


def private_ip(value):
    """Match firmware's initial RFC1918/last-octet restrictions."""
    octets = ipaddress.IPv4Address(value).packed
    first, second, _, last = octets
    if last in (0, 255) or not (
        first == 10
        or first == 172
        and 16 <= second <= 31
        or first == 192
        and second == 168
    ):
        raise ValueError("Private unicast IPv4 required")
    return octets


def encode_hybrid(meter, reference, uuid, direct=False, independent=False):
    """Return the exact 56-byte version 1 record."""
    a, b = private_ip(meter), private_ip(reference)
    if a == b or not re.fullmatch(
        r"[0-9a-fA-F]{8}-(?:[0-9a-fA-F]{4}-){3}[0-9a-fA-F]{12}", uuid
    ):
        raise ValueError("Distinct targets and valid check UUID required")
    flags = 1 | (2 if direct else 0) | (4 if independent else 0)
    body = b"PWHC" + bytes((1, flags, 0, 0)) + a + b + uuid.encode("ascii")
    return body + struct.pack("<I", zlib.crc32(body))
