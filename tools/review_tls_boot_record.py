#!/usr/bin/env python3
"""Offline reconciliation of TLS boot record bytes; never authorize recovery."""
import argparse
import hashlib
import json
import re
import struct
import zlib
from pathlib import Path

SIZE = 84


def decode(raw):
    """Parse exact PWTB v1 bytes and reject accidental or semantic corruption."""
    if len(raw) != SIZE or raw[:8] != b"PWTB\x01\x00\x00\x00":
        raise ValueError("record header or size")
    if zlib.crc32(raw[:80]) != struct.unpack_from("<I", raw, 80)[0]:
        raise ValueError("record CRC")
    generation, sequence = struct.unpack_from("<QQ", raw, 56)
    if not generation or not any(raw[8:24]) or not any(raw[24:56]):
        raise ValueError("empty trust binding")
    entropy = raw[72:80]
    if bool(sequence) != any(entropy):
        raise ValueError("invalid epoch entropy")
    return raw[8:64], sequence, entropy


def pinned(raw, expected):
    """Require an independently reviewed exact SHA256, not a self-seal."""
    if not re.fullmatch(r"[a-f0-9]{64}", expected):
        raise ValueError("invalid reviewed digest")
    if hashlib.sha256(raw).hexdigest() != expected:
        raise ValueError("reviewed digest mismatch")
    return decode(raw)


def review(previous, proposed, observed, previous_sha, proposed_sha):
    """Classify only exact reviewed byte matches, not physical durability."""
    old_trust, old_seq, old_entropy = pinned(previous, previous_sha)
    new_trust, new_seq, new_entropy = pinned(proposed, proposed_sha)
    if (old_trust != new_trust or new_seq != old_seq + 1 or
            old_entropy == new_entropy):
        raise ValueError("invalid reviewed transition")
    try:
        decode(observed)
    except ValueError:
        state = "invalid_observation"
    else:
        if observed == previous:
            state = "exact_previous"
        elif observed == proposed:
            state = "exact_proposed"
        else:
            state = "unexpected_record"
    return {"observed_state": state, "manual_reconciliation_required": True,
            "write_authorized": False, "retry_authorized": False,
            "boot_id_released": False, "physical_durability_verified": False}


def read_record(path):
    """Accept only bounded regular non-symlink files."""
    if path.is_symlink() or not path.is_file():
        raise ValueError("not a regular record file")
    with path.open("rb") as stream:
        return stream.read(SIZE + 1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("previous", type=Path)
    parser.add_argument("proposed", type=Path)
    parser.add_argument("observed", type=Path)
    parser.add_argument("--previous-sha256", required=True)
    parser.add_argument("--proposed-sha256", required=True)
    args = parser.parse_args()
    try:
        result = review(read_record(args.previous), read_record(args.proposed),
                        read_record(args.observed), args.previous_sha256,
                        args.proposed_sha256)
    except (OSError, ValueError):
        parser.exit(2, "TLS boot record reconciliation: invalid input\n")
    print(json.dumps(result, sort_keys=True))
    return 0 if result["observed_state"] in ("exact_previous", "exact_proposed") else 1


if __name__ == "__main__":
    raise SystemExit(main())
