#!/usr/bin/env python3
"""Prepare a PRIVATE fresh-device NVS image; never connect or flash a device."""
import argparse
import csv
import getpass
import os
import pathlib
import subprocess
import sys
import tempfile
import warnings

NVS_SIZE = 0x6000


def encode_profile(ssid, password):
    """Encode one atomic, versioned Wi-Fi blob."""
    ssid = ssid.encode("utf-8")
    password = password.encode("ascii")
    if not 1 <= len(ssid) <= 32 or b"\0" in ssid:
        raise ValueError("SSID must be 1–32 non-NUL UTF-8 bytes")
    if not 8 <= len(password) <= 63 or any(not 32 <= b <= 126 for b in password):
        raise ValueError("Password must be 8–63 printable ASCII bytes")
    return bytes((1, 1, len(ssid), len(password))) + ssid.ljust(32, b"\0") + password.ljust(63, b"\0")


def write_settings(source, profile, hybrid, shelly, telegram=None, admins=None):
    """Write the private temporary SDK CSV.

    Each profile goes into its own namespace under the key "profile".
    The optional Telegram admin list is stored next to the Telegram
    profile under the key "admins".
    """
    with source.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerows([
            ("key", "type", "encoding", "value"),
            ("powerwatch", "namespace", "", ""),
            ("schema", "data", "u32", "1"),
            ("pw_wifi", "namespace", "", ""),
            ("profile", "data", "hex2bin", profile.hex()),
        ])
        for namespace, blob in (("pw_hybrid", hybrid), ("pw_shelly", shelly),
                                ("pw_telegram", telegram)):
            if blob is not None:
                writer.writerows([
                    (namespace, "namespace", "", ""),
                    ("profile", "data", "hex2bin", blob.hex()),
                ])
        if admins is not None:
            writer.writerow(("admins", "data", "hex2bin", admins.hex()))


def generate(generator, output, profile, hybrid=None, shelly=None, telegram=None,
             admins=None):
    """Generate into a new private directory; remove failed scratch output."""
    if admins is not None and telegram is None:
        raise ValueError("Telegram admins require Telegram profile")
    if telegram is not None and shelly is None:
        raise ValueError("Telegram profile requires Shelly profile")
    if shelly is not None and hybrid is None:
        raise ValueError("Shelly profile requires hybrid profile")
    if not generator.is_file():
        raise ValueError("ESP-IDF NVS generator not found")
    output.mkdir(mode=0o700, parents=False, exist_ok=False)
    try:
        with tempfile.TemporaryDirectory(prefix=".nvs-", dir=output) as work:
            source = pathlib.Path(work) / "settings.csv"
            image = pathlib.Path(work) / "nvs.bin"
            write_settings(source, profile, hybrid, shelly, telegram, admins)
            result = subprocess.run(
                [sys.executable, str(generator), "generate", str(source),
                 str(image), hex(NVS_SIZE)],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False,
            )
            if result.returncode or not image.is_file() or image.stat().st_size != NVS_SIZE:
                raise ValueError("NVS generator failed or returned unexpected size")
            os.chmod(image, 0o600)
            image.rename(output / "nvs.bin")
    except BaseException:
        # Only our newly created empty directory; never recurse over user data.
        try:
            output.rmdir()
        except OSError:
            pass
        raise


def parse_args():
    """Read and check command-line options."""
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--idf-path", type=pathlib.Path,
                        help="ESP-IDF folder that holds the NVS generator")
    source.add_argument("--generator", type=pathlib.Path,
                        help="Path to nvs_partition_gen.py, for example from "
                             "'pip install esp-idf-nvs-partition-gen'")
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--hybrid", action="store_true",
                        help="Include a dedicated power-check profile")
    parser.add_argument("--direct-mains", action="store_true",
                        help="Attest that Shelly is powered by monitored mains")
    parser.add_argument("--independent-reference", action="store_true",
                        help="Attest that reference remains on backup power")
    parser.add_argument("--shelly", action="store_true",
                        help="Include IP-bound Shelly Digest credentials")
    parser.add_argument("--telegram", action="store_true",
                        help="Include private Telegram profile (no delivery initialization)")
    parser.add_argument("--telegram-admins", action="store_true",
                        help="Ask for Telegram user IDs allowed to send bot commands")
    args = parser.parse_args()
    if args.telegram and not args.shelly:
        parser.error("--telegram requires --shelly and --hybrid")
    if args.telegram_admins and not args.telegram:
        parser.error("--telegram-admins requires --telegram")
    if args.shelly and not args.hybrid:
        parser.error("--shelly requires --hybrid")
    if not args.hybrid and (args.direct_mains or args.independent_reference):
        parser.error("Topology flags require --hybrid")
    return parser, args


def ask_device_profiles(args):
    """Ask hidden questions and return (hybrid, shelly, telegram, admins) blobs.

    A blob is None when its option was not given on the command line.
    """
    hybrid = shelly = telegram = admins = None
    if args.hybrid:
        from hybrid_profile import encode_hybrid
        meter = getpass.getpass("Shelly IPv4 (hidden): ")
        reference = getpass.getpass("Reference IPv4 (hidden): ")
        uuid = getpass.getpass("Dedicated Healthchecks UUID (hidden): ")
        hybrid = encode_hybrid(
            meter, reference, uuid, args.direct_mains,
            args.independent_reference,
        )
    if args.shelly:
        from shelly_profile import encode_shelly
        realm = getpass.getpass("Shelly Digest realm (hidden): ")
        secret = getpass.getpass("Shelly Digest password (hidden): ")
        shelly = encode_shelly(meter, realm, secret)
    if args.telegram:
        from telegram_profile import encode_telegram
        chat = int(getpass.getpass("Telegram chat ID (hidden): "))
        token = getpass.getpass("Telegram bot token (hidden): ")
        telegram = encode_telegram(meter, chat, token)
    if args.telegram_admins:
        from telegram_profile import encode_admins, parse_admins
        ids = getpass.getpass("Telegram admin user IDs, comma separated (hidden): ")
        admins = encode_admins(parse_admins(ids))
    return hybrid, shelly, telegram, admins


def main():
    """Read secrets without echo, and generate an unencrypted local image."""
    parser, args = parse_args()
    os.umask(0o077)
    try:
        with warnings.catch_warnings():
            warnings.simplefilter("error", getpass.GetPassWarning)
            ssid = getpass.getpass("Wi-Fi SSID (hidden): ")
            password = getpass.getpass("Wi-Fi password (hidden): ")
            blobs = ask_device_profiles(args)
        profile = encode_profile(ssid, password)
        generator = args.generator or (
            args.idf_path / "components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py")
        generate(generator, args.output, profile, *blobs)
    except (OSError, ValueError, UnicodeError, getpass.GetPassWarning) as exc:
        parser.exit(1, f"Provisioning: FAIL ({type(exc).__name__}); no flash attempted\n")
    print("Provisioning: PASS; private unencrypted NVS image created; no flash attempted")


if __name__ == "__main__":
    main()
