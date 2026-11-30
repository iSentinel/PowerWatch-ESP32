"""Qualify the actual SDK NVS generator with synthetic data only."""
import os
import pathlib
import runpy
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
TOOL = runpy.run_path(str(ROOT / "tools/provision_wifi.py"))


def main():
    """Create and check a temporary image using the installed SDK."""
    generator = pathlib.Path(os.environ["IDF_PATH"]) / (
        "components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py"
    )
    with tempfile.TemporaryDirectory() as tmp:
        dest = pathlib.Path(tmp) / "fixture"
        record = TOOL["encode_profile"]("PowerWatch-QA", "fake-pass-123")
        encode = runpy.run_path(str(ROOT / "tools/hybrid_profile.py"))["encode_hybrid"]
        hybrid = encode("192.168.1.10", "192.168.1.1",
                        "01234567-89ab-cdef-0123-456789abcdef", True, True)
        TOOL["generate"](generator, dest, record, hybrid)
        data = (dest / "nvs.bin").read_bytes()
        assert len(data) == TOOL["NVS_SIZE"]
        assert record in data and hybrid in data, "fixture blob not found"
        assert (dest / "nvs.bin").stat().st_mode & 0o777 == 0o600
    print("SDK NVS fixture: PASS (synthetic only, no artifact retained)")


if __name__ == "__main__":
    main()
