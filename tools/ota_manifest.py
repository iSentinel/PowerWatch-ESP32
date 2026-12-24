#!/usr/bin/env python3
"""Validate a proposed app-only OTA manifest and local image, without I/O to
devices.
"""

import argparse
import hashlib
import json
import pathlib
import re

MAX_MANIFEST = 2048
MAX_IMAGE = 6 * 1024 * 1024
MAX_SEQUENCE = (1 << 64) - 1
FIELDS = {
    "schema",
    "project",
    "board",
    "profile",
    "kind",
    "version",
    "sequence",
    "commit",
    "image_size",
    "image_sha256",
    "partition_sha256",
}


def unique_object(pairs):
    """Reject duplicate keys."""
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("Duplicate manifest key")
        result[key] = value
    return result


def release_version(value):
    """Return a bounded numeric release tuple; no prerelease aliases."""
    if not isinstance(value, str) or not re.fullmatch(
        r"(0|[1-9][0-9]{0,4})\.(0|[1-9][0-9]{0,4})\.(0|[1-9][0-9]{0,4})", value
    ):
        raise ValueError("Invalid release version")
    parts = tuple(map(int, value.split(".")))
    if any(part > 65535 for part in parts) or parts == (0, 0, 0):
        raise ValueError("Invalid release version")
    return parts


def digest(value, length):
    """Require a canonical lowercase hexadecimal identity."""
    return (
        isinstance(value, str)
        and re.fullmatch(rf"[0-9a-f]{{{length}}}", value) is not None
    )


def validate(value):
    """Check the exact candidate schema without asserting authenticity."""
    if not isinstance(value, dict) or set(value) != FIELDS:
        raise ValueError("Invalid manifest fields")
    if type(value["schema"]) is not int or value["schema"] != 1:
        raise ValueError("Invalid schema")
    for key, expected in (
        ("project", "powerwatch"),
        ("board", "waveshare_s3_geek"),
        ("profile", "release"),
        ("kind", "app-only"),
    ):
        if value[key] != expected:
            raise ValueError(f"Incompatible {key}")
    release_version(value["version"])
    if (
        type(value["sequence"]) is not int
        or not 1 <= value["sequence"] <= MAX_SEQUENCE
    ):
        raise ValueError("Invalid release sequence")
    if (
        type(value["image_size"]) is not int
        or not 1 <= value["image_size"] <= MAX_IMAGE
    ):
        raise ValueError("Invalid image size")
    for key, size in (
        ("commit", 40),
        ("image_sha256", 64),
        ("partition_sha256", 64),
    ):
        if not digest(value[key], size) or value[key] == "0" * size:
            raise ValueError(f"Invalid {key}")


def canonical(value):
    """Serialize a validated manifest to exact ASCII bytes."""
    validate(value)
    return (
        json.dumps(
            value, sort_keys=True, separators=(",", ":"), ensure_ascii=True
        )
        + "\n"
    ).encode("ascii")


def decode(data):
    """Require exactly one canonical manifest with no trailing content."""
    if not isinstance(data, bytes) or not 0 < len(data) <= MAX_MANIFEST:
        raise ValueError("Invalid manifest length")
    value = json.loads(data.decode("ascii"), object_pairs_hook=unique_object)
    if canonical(value) != data:
        raise ValueError("Noncanonical manifest")
    return value


def check_image(value, image):
    """Compare bounded application bytes against the manifest."""
    validate(value)
    if len(image) != value["image_size"]:
        raise ValueError("Image length mismatch")
    if hashlib.sha256(image).hexdigest() != value["image_sha256"]:
        raise ValueError("Image digest mismatch")


def compatible(value, partition_sha256, installed_version, installed_sequence):
    """Require exact layout and strict increases in both version and
    sequence.
    """
    validate(value)
    if (
        not digest(partition_sha256, 64)
        or value["partition_sha256"] != partition_sha256
    ):
        raise ValueError("Partition identity mismatch")
    if (
        type(installed_sequence) is not int
        or not 0 <= installed_sequence <= MAX_SEQUENCE
    ):
        raise ValueError("Invalid installed sequence")
    if value["sequence"] <= installed_sequence or release_version(
        value["version"]
    ) <= release_version(installed_version):
        raise ValueError("Non-increasing release")


def read_bounded(path, maximum):
    """Read only a bounded regular file; no directory or symlink input."""
    if path.is_symlink() or not path.is_file():
        raise ValueError("Expected a regular file")
    with path.open("rb") as stream:
        data = stream.read(maximum + 1)
    if not 0 < len(data) <= maximum:
        raise ValueError("File size out of bounds")
    return data


def main():
    """Inspect an offline candidate; never authorize installation."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=pathlib.Path)
    parser.add_argument("image", type=pathlib.Path)
    parser.add_argument("--partition-sha256", required=True)
    parser.add_argument("--installed-version", required=True)
    parser.add_argument("--installed-sequence", required=True, type=int)
    args = parser.parse_args()
    try:
        value = decode(read_bounded(args.manifest, MAX_MANIFEST))
        compatible(
            value,
            args.partition_sha256,
            args.installed_version,
            args.installed_sequence,
        )
        check_image(value, read_bounded(args.image, MAX_IMAGE))
    except (OSError, ValueError, RecursionError) as exc:
        parser.exit(1, f"OTA manifest: FAIL: {exc}\n")
    print(
        "OTA manifest: PASS (unsigned inspection only; NOT authorized for "
        "installation)"
    )


if __name__ == "__main__":
    main()
