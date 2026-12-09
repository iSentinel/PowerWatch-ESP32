#!/usr/bin/env python3
"""Review a bounded passive diagnostic capture without granting authority."""
import argparse
import hashlib
import json
import re
from pathlib import Path

MAX_BYTES = 4 * 1024 * 1024
MARKER = re.compile(
    r"I \(([0-9]{1,12})\) pw_tls_ro: TLS read-only diagnostic: "
    r"source=(inactive|unknown); no activation"
)
COLOR = re.compile(r"\x1b\[(?:0;32|32|0)m")


def review(raw, expected):
    """Require one exact marker in independently reviewed capture bytes."""
    if not raw or len(raw) > MAX_BYTES:
        raise ValueError("capture size")
    if not re.fullmatch(r"[a-f0-9]{64}", expected) or (
            hashlib.sha256(raw).hexdigest() != expected):
        raise ValueError("capture digest mismatch")
    records = []
    for line in raw.decode("utf-8").splitlines():
        if "pw_tls_ro" not in line and "TLS read-only diagnostic" not in line:
            continue
        match = MARKER.fullmatch(COLOR.sub("", line))
        if not match:
            raise ValueError("malformed diagnostic marker")
        records.append(match.group(2))
        if len(records) > 1:
            raise ValueError("duplicate diagnostic marker")
    if len(records) != 1:
        raise ValueError("missing diagnostic marker")
    return {"source_state": records[0], "capture_sha256": expected,
            "marker_consistent": True, "manual_review_required": True,
            "physical_evidence_authenticated": False,
            "isolation_verified": False, "flash_authorized": False,
            "entropy_activation_authorized": False, "nvs_write_authorized": False,
            "tls_session_authorized": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--expected-sha256", required=True)
    args = parser.parse_args()
    try:
        if args.capture.is_symlink() or not args.capture.is_file():
            raise ValueError("regular capture required")
        with args.capture.open("rb") as stream:
            result = review(stream.read(MAX_BYTES + 1), args.expected_sha256)
    except (OSError, ValueError, TypeError):
        parser.exit(2, "TLS passive log review: invalid capture\n")
    print(json.dumps(result, sort_keys=True))
    return 0 if result["source_state"] == "inactive" else 1


if __name__ == "__main__":
    raise SystemExit(main())
