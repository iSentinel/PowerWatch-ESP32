#!/usr/bin/env python3
"""Verify a GEEK QA artifact without flashing or executing its content."""
import argparse
import hashlib
import json
import pathlib
import re

EXPECTED = {
    0x0: ("bootloader/bootloader.bin", 0x8000),
    0x8000: ("partition_table/partition-table.bin", 0x1000),
    0xf000: ("ota_data_initial.bin", 0x2000),
    0x20000: ("powerwatch.bin", 0x600000),
}
METADATA = {"flasher_args.json", "SOURCE_COMMIT"}
NAMES = {name for name, _ in EXPECTED.values()} | METADATA


def file_bytes(root, name):
    """Reject missing files and symlinks in the artifact path."""
    target = root / name
    for parent in (target, *target.parents):
        if parent == root:
            break
        if parent.is_symlink():
            raise ValueError(f"Symlink rejected: {name}")
    if not target.is_file():
        raise ValueError(f"Missing file: {name}")
    return target.read_bytes()


def verify_checksums(root):
    """Require exactly the expected checksum entries and match all bytes."""
    checksums = {}
    for line in file_bytes(root, "SHA256SUMS").decode().splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  ([A-Za-z0-9_./-]+)", line)
        if not match:
            raise ValueError("Malformed checksum entry")
        digest, name = match.groups()
        if name not in NAMES or name in checksums:
            raise ValueError(f"Unexpected or duplicate entry: {name}")
        checksums[name] = digest
    if set(checksums) != NAMES:
        raise ValueError("Incomplete checksum manifest")
    for name, digest in checksums.items():
        if hashlib.sha256(file_bytes(root, name)).hexdigest() != digest:
            raise ValueError(f"SHA256 mismatch: {name}")


def verify_layout(root):
    """Check SDK flashing metadata against the reviewed partition layout."""
    args = json.loads(file_bytes(root, "flasher_args.json"))
    if args["extra_esptool_args"]["chip"] != "esp32s3":
        raise ValueError("Wrong target chip")
    if args["flash_settings"]["flash_size"].upper() != "16MB":
        raise ValueError("Wrong flash size")
    files = args["flash_files"]
    offsets = {int(key, 0): val for key, val in files.items()}
    if len(offsets) != len(files) or offsets != {
        offset: name for offset, (name, _) in EXPECTED.items()
    }:
        raise ValueError("Flash layout mismatch")
    for name, limit in EXPECTED.values():
        if not 0 < len(file_bytes(root, name)) <= limit:
            raise ValueError(f"Invalid binary size: {name}")


def verify(root, commit):
    """Verify provenance label, checksums and layout; not a signature check."""
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ValueError("Expected full Git commit SHA")
    if root.is_symlink() or not root.is_dir():
        raise ValueError("Invalid artifact directory")
    verify_checksums(root)
    if file_bytes(root, "SOURCE_COMMIT").decode().strip() != commit:
        raise ValueError("Source commit mismatch")
    verify_layout(root)


def main():
    """Report pass/fail without touching any serial device."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=pathlib.Path)
    parser.add_argument("--commit", required=True)
    args = parser.parse_args()
    try:
        verify(args.directory.absolute(), args.commit)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.exit(1, f"QA artifact: FAIL: {exc}\n")
    print("QA artifact: PASS (integrity/layout only; not signed or flashed)")


if __name__ == "__main__":
    main()
