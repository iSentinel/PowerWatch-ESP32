#!/usr/bin/env python3
"""Verify a GEEK QA artifact without flashing or executing its content."""
import argparse
import hashlib
import json
import pathlib
import re
import struct

EXPECTED = {
    0x0: ("bootloader/bootloader.bin", 0x8000),
    0x8000: ("partition_table/partition-table.bin", 0x1000),
    0xf000: ("ota_data_initial.bin", 0x2000),
    0x20000: ("powerwatch.bin", 0x600000),
}
# Reviewed unsigned GEEK table (ESP-IDF v5.5.6, no partition flags).
PARTITIONS = (
    (1, 2, 0x9000, 0x6000, b"nvs"),
    (1, 0, 0xf000, 0x2000, b"otadata"),
    (1, 1, 0x11000, 0x1000, b"phy_init"),
    (0, 16, 0x20000, 0x600000, b"ota_0"),
    (0, 17, 0x620000, 0x600000, b"ota_1"),
    (1, 3, 0xc20000, 0x20000, b"coredump"),
)
PARTITION_BYTES = 0xc00
MD5_HEADER = b"\xeb\xeb" + b"\xff" * 14
METADATA = {"flasher_args.json", "SOURCE_COMMIT"}
NAMES = {name for name, _ in EXPECTED.values()} | METADATA
CARDLESS_PROFILE = "cardless-local"
CARDLESS_NAMES = NAMES | {"BUILD_PROFILE", "sdkconfig"}
CARDLESS_DISABLED = (
    "HISTORY_LIVE", "HISTORY_QA", "SD_PROBE", "SCHEDULE_PREVIEW",
    "LOCAL_MANAGEMENT_QA", "HA_QA", "ESPNOW_QA", "TLS_FIXTURE_QA", "TLS_READ_ONLY_QA",
)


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


def verify_checksums(root, names=NAMES, expected_manifest_sha256=None):
    """Require exactly the expected checksum entries and match all bytes."""
    manifest = file_bytes(root, "SHA256SUMS")
    if expected_manifest_sha256 is not None:
        if not re.fullmatch(r"[0-9a-f]{64}", expected_manifest_sha256):
            raise ValueError("Expected manifest SHA256 must be 64 lowercase hex digits")
        if hashlib.sha256(manifest).hexdigest() != expected_manifest_sha256:
            raise ValueError("Independent manifest SHA256 mismatch")
    checksums = {}
    for line in manifest.decode().splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  ([A-Za-z0-9_./-]+)", line)
        if not match:
            raise ValueError("Malformed checksum entry")
        digest, name = match.groups()
        if name not in names or name in checksums:
            raise ValueError(f"Unexpected or duplicate entry: {name}")
        checksums[name] = digest
    if set(checksums) != names:
        raise ValueError("Incomplete checksum manifest")
    for name, digest in checksums.items():
        if hashlib.sha256(file_bytes(root, name)).hexdigest() != digest:
            raise ValueError(f"SHA256 mismatch: {name}")


def verify_partition_table(root):
    """Verify exact unsigned GEEK binary records, digest and padding."""
    data = file_bytes(root, "partition_table/partition-table.bin")
    if len(data) != PARTITION_BYTES:
        raise ValueError("Partition table length mismatch")
    for index, (kind, subtype, offset, size, name) in enumerate(PARTITIONS):
        fields = struct.unpack_from("<HBBII16sI", data, index * 32)
        expected = (0x50aa, kind, subtype, offset, size,
                    name.ljust(16, b"\x00"), 0)
        if fields != expected:
            raise ValueError(f"Partition record mismatch: {name.decode()}")
    end = len(PARTITIONS) * 32
    digest = hashlib.md5(data[:end], usedforsecurity=False).digest()
    if data[end:end + 32] != MD5_HEADER + digest:
        raise ValueError("Partition MD5 mismatch")
    if data[end + 32:] != b"\xff" * (PARTITION_BYTES - end - 32):
        raise ValueError("Partition padding mismatch")


def unique_object(pairs):
    """Reject ambiguous JSON objects rather than silently choosing a value."""
    obj = {}
    for key, value in pairs:
        if key in obj:
            raise ValueError(f"Duplicate JSON key: {key}")
        obj[key] = value
    return obj


def verify_initial_ota_data(root):
    """The unsigned initial-flash bundle must contain erased OTA metadata."""
    data = file_bytes(root, "ota_data_initial.bin")
    if data != b"\xff" * 0x2000:
        raise ValueError("Initial OTA metadata is not exactly 8192 erased bytes")


def verify_layout(root):
    """Check SDK flashing metadata against the reviewed partition layout."""
    args = json.loads(file_bytes(root, "flasher_args.json"),
                      object_pairs_hook=unique_object)
    if args["extra_esptool_args"]["chip"] != "esp32s3":
        raise ValueError("Wrong target chip")
    if args["flash_settings"] != {
        "flash_mode": "dio", "flash_size": "16MB", "flash_freq": "80m"
    }:
        raise ValueError("Wrong flash settings")
    if args["write_flash_args"] != [
        "--flash_mode", "dio", "--flash_size", "16MB", "--flash_freq", "80m"
    ]:
        raise ValueError("Wrong write_flash_args")
    files = args["flash_files"]
    offsets = {int(key, 0): val for key, val in files.items()}
    if len(offsets) != len(files) or offsets != {
        offset: name for offset, (name, _) in EXPECTED.items()
    }:
        raise ValueError("Flash layout mismatch")
    for name, limit in EXPECTED.values():
        if not 0 < len(file_bytes(root, name)) <= limit:
            raise ValueError(f"Invalid binary size: {name}")


def verify_cardless_config(root):
    """Check the manifest-bound effective configuration, not binary attestation."""
    if file_bytes(root, "BUILD_PROFILE") != b"cardless-local\n":
        raise ValueError("Build profile mismatch")
    expected = {"CONFIG_POWERWATCH_LOCAL_HYBRID=y"}
    expected.update(f"# CONFIG_POWERWATCH_{name} is not set"
                    for name in CARDLESS_DISABLED)
    lines = file_bytes(root, "sdkconfig").decode().splitlines()
    actual = [line for line in lines
              if line.startswith(("CONFIG_POWERWATCH_", "# CONFIG_POWERWATCH_"))]
    if len(actual) != len(expected) or set(actual) != expected:
        raise ValueError("Cardless effective configuration mismatch")
    target = [line for line in lines if line.startswith("CONFIG_IDF_TARGET=")]
    if target != ['CONFIG_IDF_TARGET="esp32s3"']:
        raise ValueError("Cardless target mismatch")


def verify(root, commit, profile="foundation", expected_manifest_sha256=None):
    """Verify provenance label, checksums and layout; not a signature check."""
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ValueError("Expected full Git commit SHA")
    if root.is_symlink() or not root.is_dir():
        raise ValueError("Invalid artifact directory")
    if profile not in ("foundation", CARDLESS_PROFILE):
        raise ValueError("Unknown build profile")
    names = CARDLESS_NAMES if profile == CARDLESS_PROFILE else NAMES
    verify_checksums(root, names, expected_manifest_sha256)
    if profile == CARDLESS_PROFILE:
        verify_cardless_config(root)
    if file_bytes(root, "SOURCE_COMMIT").decode().strip() != commit:
        raise ValueError("Source commit mismatch")
    verify_layout(root)
    verify_partition_table(root)
    verify_initial_ota_data(root)


def main():
    """Report pass/fail without touching any serial device."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=pathlib.Path)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--profile", choices=("foundation", CARDLESS_PROFILE),
                        default="foundation")
    parser.add_argument("--expected-manifest-sha256",
                        help="Independent SHA256 of SHA256SUMS from trusted CI")
    args = parser.parse_args()
    try:
        verify(args.directory.absolute(), args.commit, args.profile,
               args.expected_manifest_sha256)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.exit(1, f"QA artifact: FAIL: {exc}\n")
    if args.expected_manifest_sha256 is not None:
        print("Independent manifest SHA256: MATCH")
    print("QA artifact: PASS (integrity/layout only; not signed or flashed)")


if __name__ == "__main__":
    main()
