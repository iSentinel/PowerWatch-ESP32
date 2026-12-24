"""Qualify the actual SDK NVS generator with synthetic data only."""

import os
import pathlib
import runpy
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
TOOL = runpy.run_path(str(ROOT / "tools/provision_wifi.py"))


def fixture_blobs():
    """Return synthetic (Wi-Fi, hybrid, Shelly, Telegram, admins) blobs."""
    sys.path.insert(0, str(ROOT / "tools"))
    from shelly_profile import encode_shelly
    from telegram_profile import encode_admins, encode_telegram

    encode = runpy.run_path(str(ROOT / "tools/hybrid_profile.py"))[
        "encode_hybrid"
    ]
    return (
        TOOL["encode_profile"]("PowerWatch-QA", "fake-pass-123"),
        encode(
            "192.168.1.10",
            "192.168.1.1",
            "01234567-89ab-cdef-0123-456789abcdef",
            True,
            True,
        ),
        encode_shelly("192.168.1.10", "shellypro3em-fixture", "fixture-pass"),
        encode_telegram("192.168.1.10", -123, "1:fixture"),
        encode_admins([77]),
    )


def main():
    """Create and check a temporary image using the installed SDK."""
    generator = pathlib.Path(os.environ["IDF_PATH"]) / (
        "components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py"
    )
    blobs = fixture_blobs()
    with tempfile.TemporaryDirectory() as tmp:
        dest = pathlib.Path(tmp) / "fixture"
        TOOL["generate"](generator, dest, *blobs)
        data = (dest / "nvs.bin").read_bytes()
        assert len(data) == TOOL["NVS_SIZE"]
        assert all(blob in data for blob in blobs), "fixture blob not found"
        assert (dest / "nvs.bin").stat().st_mode & 0o777 == 0o600
    print("SDK NVS fixture: PASS (synthetic only, no artifact retained)")


if __name__ == "__main__":
    main()
