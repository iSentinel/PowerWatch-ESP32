#!/usr/bin/env python3
"""Verify canonical boot-local loopback QA plan bytes, not owner approval."""
import argparse
import hashlib
import json
import re
from pathlib import Path

MAX_BYTES = 4096
DIGESTS = {"commit": 40, "board": 32, "boot": 32,
           "root": 64, "leaf": 64}
FIELDS = set(DIGESTS) | {"schema", "scope", "port", "not_before_ms", "expires_ms"}


def unique(pairs):
    """Reject duplicate JSON keys before canonicalizing."""
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate key")
        result[key] = value
    return result


def canonical(plan):
    """Use ASCII sorted compact JSON with exactly one terminal LF."""
    return (json.dumps(plan, sort_keys=True, separators=(",", ":"),
                       ensure_ascii=True, allow_nan=False) + "\n").encode("ascii")


def verify(data, expected):
    """Bind the exact reviewed bytes and enforce the offline policy schema."""
    if not data or len(data) > MAX_BYTES:
        raise ValueError("plan size")
    if not re.fullmatch(r"[a-f0-9]{64}", expected):
        raise ValueError("expected digest format")
    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        raise ValueError("independent digest mismatch")
    plan = json.loads(data.decode("ascii"), object_pairs_hook=unique)
    if not isinstance(plan, dict) or set(plan) != FIELDS or canonical(plan) != data:
        raise ValueError("canonical schema mismatch")
    if type(plan["schema"]) is not int or plan["schema"] != 1:
        raise ValueError("schema version")
    if plan["scope"] != "ONE_BOOT_LOOPBACK_TLS_HANDSHAKE_ONLY":
        raise ValueError("scope mismatch")
    for name, length in DIGESTS.items():
        value = plan[name]
        if not isinstance(value, str) or not re.fullmatch(
                rf"[a-f0-9]{{{length}}}", value) or not int(value, 16):
            raise ValueError("identity field")
    if plan["root"] == plan["leaf"]:
        raise ValueError("distinct certificates required")
    if type(plan["port"]) is not int or not 1024 <= plan["port"] <= 65535:
        raise ValueError("port")
    start, end = plan["not_before_ms"], plan["expires_ms"]
    if type(start) is not int or type(end) is not int or not (
            0 <= start < end <= (1 << 64) - 1 and end - start <= 60000):
        raise ValueError("monotonic window")
    return {"plan_sha256": actual, "offline_plan_valid": True,
            "owner_approval_verified": False, "runtime_authorized": False,
            "physical_acceptance": False}


def main():
    """Do not echo plan fields, execute its content, or contact the device."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("plan", type=Path)
    parser.add_argument("--expected-sha256", required=True)
    args = parser.parse_args()
    try:
        if args.plan.is_symlink() or not args.plan.is_file():
            raise ValueError("regular plan file required")
        with args.plan.open("rb") as stream:
            report = verify(stream.read(MAX_BYTES + 1), args.expected_sha256)
    except (OSError, ValueError, TypeError, RecursionError):
        parser.exit(1, "TLS fixture plan: FAIL\n")
    print(json.dumps(report, sort_keys=True))


if __name__ == "__main__":
    main()
