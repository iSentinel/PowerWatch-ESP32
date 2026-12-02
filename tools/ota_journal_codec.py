"""Offline fixed-size OTA journal codec; CRC detects damage, not authenticity."""
import struct
import zlib

from ota_boot_policy import Identity, Journal, Stage, valid_journal
from ota_manifest import release_version

MAGIC = b"PWOT"
HEADER = struct.Struct("<4sBBH")
IDENTITY = struct.Struct("<HHHBBQ32s")
CRC = struct.Struct("<I")
SIZE = HEADER.size + 2 * IDENTITY.size + CRC.size
STAGES = {Stage.STABLE: 1, Stage.PREPARED: 2, Stage.APPROVED: 3}
CODES = {value: key for key, value in STAGES.items()}


def encode_identity(identity):
    """Encode exact version, slot, sequence and image digest."""
    return IDENTITY.pack(*release_version(identity.version), identity.slot, 0,
                         identity.sequence, bytes.fromhex(identity.sha256))


def decode_identity(data):
    """Reject noncanonical reserved bytes before constructing identity."""
    major, minor, patch, slot, reserved, sequence, digest = IDENTITY.unpack(data)
    if reserved:
        raise ValueError("Reserved identity byte is nonzero")
    return Identity(f"{major}.{minor}.{patch}", sequence, digest.hex(), slot)


def encode(journal):
    """Serialize a valid journal; stable candidate bytes must be all zero."""
    if not valid_journal(journal):
        raise ValueError("Invalid OTA journal")
    candidate = (bytes(IDENTITY.size) if journal.candidate is None
                 else encode_identity(journal.candidate))
    payload = (HEADER.pack(MAGIC, 1, STAGES[journal.stage], 0)
               + encode_identity(journal.confirmed) + candidate)
    return payload + CRC.pack(zlib.crc32(payload))


def decode(data):
    """Require exact shape, CRC, canonical stage/identity and semantic validity."""
    if not isinstance(data, bytes) or len(data) != SIZE:
        raise ValueError("Invalid OTA journal size")
    payload, checksum = data[:-CRC.size], data[-CRC.size:]
    if zlib.crc32(payload) != CRC.unpack(checksum)[0]:
        raise ValueError("OTA journal CRC mismatch")
    magic, schema, code, reserved = HEADER.unpack_from(payload)
    if magic != MAGIC or schema != 1 or code not in CODES or reserved:
        raise ValueError("Invalid OTA journal header")
    offset = HEADER.size
    confirmed = decode_identity(payload[offset:offset + IDENTITY.size])
    raw_candidate = payload[offset + IDENTITY.size:]
    stage = CODES[code]
    if stage is Stage.STABLE:
        if any(raw_candidate):
            raise ValueError("Unexpected stable candidate")
        candidate = None
    else:
        candidate = decode_identity(raw_candidate)
    journal = Journal(confirmed, stage, candidate)
    if not valid_journal(journal) or encode(journal) != data:
        raise ValueError("Invalid OTA journal identity")
    return journal
