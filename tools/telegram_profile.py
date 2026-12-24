"""Encode a private offline Telegram profile; no network or delivery
initialization.
"""

import re
import struct
import zlib

from hybrid_profile import private_ip

MAX_ID = (1 << 52) - 1


def encode_telegram(meter, chat, token):
    """Build the PWTG v1 profile used by the firmware."""
    ip = private_ip(meter)
    if not isinstance(chat, int) or not chat or abs(chat) > MAX_ID:
        raise ValueError("Invalid chat ID")
    if len(token) > 128 or not re.fullmatch(
        r"[1-9][0-9]{0,15}:[A-Za-z0-9_-]+", token
    ):
        raise ValueError("Invalid bot token format")
    bot = int(token.split(":", 1)[0])
    if bot > MAX_ID:
        raise ValueError("Invalid bot ID")
    body = (
        b"PWTG"
        + bytes((1, len(token), 0, 0))
        + ip
        + struct.pack("<qQ", chat, bot)
        + token.encode("ascii").ljust(128, b"\0")
    )
    return body + struct.pack("<I", zlib.crc32(body))


def parse_admins(text):
    """Turn "123, 456" into a list of Telegram user IDs."""
    try:
        return [int(part) for part in text.split(",") if part.strip()]
    except ValueError as exc:
        raise ValueError("Admin IDs must be whole numbers") from exc


def encode_admins(ids):
    """Build the PWTA v1 record: Telegram users allowed to send commands.

    Layout: b"PWTA", version 1, count, 2 zero bytes, 4 signed 64-bit IDs
    (unused slots are zero) and a CRC32 of the first 40 bytes.
    """
    if not 1 <= len(ids) <= 4 or len(set(ids)) != len(ids):
        raise ValueError("Give 1 to 4 different admin IDs")
    if any(not isinstance(i, int) or not 0 < i <= MAX_ID for i in ids):
        raise ValueError("Invalid admin ID")
    slots = list(ids) + [0] * (4 - len(ids))
    body = b"PWTA" + bytes((1, len(ids), 0, 0)) + struct.pack("<4q", *slots)
    return body + struct.pack("<I", zlib.crc32(body))
