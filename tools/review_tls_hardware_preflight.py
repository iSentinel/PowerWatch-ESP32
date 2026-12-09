#!/usr/bin/env python3
"""Review read-only TLS hardware preflight evidence; never authorize activation."""
import argparse
import hashlib
import json
import re
from pathlib import Path

MAX_BYTES = 4096
DIGESTS = {"commit": 40, "firmware_sha256": 64, "board": 32}
FLAGS = ("disarmed_profile", "linked_isolation_pass", "stable_power",
         "recovery_available", "exclusive_lab", "rf_adc_excluded",
         "source_observation_read_only")
FIELDS = set(DIGESTS) | set(FLAGS) | {"schema", "source_state", "scope"}


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate field")
        result[key] = value
    return result


def verify(raw, reviewed_sha, expected_commit, expected_firmware, expected_board):
    """Compare exact independently reviewed bytes and expected identities."""
    if not raw or len(raw) > MAX_BYTES:
        raise ValueError("evidence size")
    if not re.fullmatch(r"[a-f0-9]{64}", reviewed_sha) or (
            hashlib.sha256(raw).hexdigest() != reviewed_sha):
        raise ValueError("reviewed evidence digest")
    evidence = json.loads(raw.decode("ascii"), object_pairs_hook=unique)
    if not isinstance(evidence, dict) or set(evidence) != FIELDS:
        raise ValueError("evidence schema")
    canonical = (json.dumps(evidence, sort_keys=True, separators=(",", ":"),
                            ensure_ascii=True, allow_nan=False) + "\n").encode("ascii")
    if raw != canonical or type(evidence["schema"]) is not int or evidence["schema"] != 1:
        raise ValueError("canonical evidence")
    if evidence["scope"] != "TLS_QA_READ_ONLY_PREFLIGHT":
        raise ValueError("scope")
    expected = (expected_commit, expected_firmware, expected_board)
    for (key, length), value in zip(DIGESTS.items(), expected):
        field = evidence[key]
        if (not isinstance(field, str) or not re.fullmatch(rf"[a-f0-9]{{{length}}}", field)
                or not int(field, 16) or field != value):
            raise ValueError("identity mismatch")
    if any(type(evidence[key]) is not bool for key in FLAGS):
        raise ValueError("invalid evidence flag")
    if evidence["source_state"] not in ("inactive", "active", "unknown"):
        raise ValueError("invalid source observation")
    return {"reviewed_record_consistent": all(evidence[key] for key in FLAGS)
            and evidence["source_state"] == "inactive",
            "physical_evidence_authenticated": False,
            "flash_authorized": False, "entropy_activation_authorized": False,
            "nvs_write_authorized": False, "tls_session_authorized": False,
            "manual_review_required": True}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("evidence", type=Path)
    parser.add_argument("--reviewed-sha256", required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--firmware-sha256", required=True)
    parser.add_argument("--board", required=True)
    args = parser.parse_args()
    try:
        if args.evidence.is_symlink() or not args.evidence.is_file():
            raise ValueError("regular evidence file required")
        with args.evidence.open("rb") as stream:
            raw = stream.read(MAX_BYTES + 1)
        report = verify(raw, args.reviewed_sha256, args.commit,
                        args.firmware_sha256, args.board)
    except (OSError, ValueError, TypeError, RecursionError):
        parser.exit(2, "TLS hardware preflight: invalid evidence\n")
    print(json.dumps(report, sort_keys=True))
    return 0 if report["reviewed_record_consistent"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
