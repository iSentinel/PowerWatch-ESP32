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
