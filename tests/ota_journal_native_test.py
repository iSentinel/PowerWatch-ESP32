"""Cross-check native C++ OTA journal records against the Python oracle."""
import pathlib
import random
import subprocess
import sys
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from ota_boot_policy import Identity, Journal, Stage
import ota_journal_codec as codec


def fixtures():
    """Build deterministic valid and intentionally invalid records."""
    rng = random.Random(812)
    records = []
    for index in range(64):
        old = Identity(f"1.2.{index+1}", index+1, rng.randbytes(32).hex(), index % 2)
        new = Identity(f"1.2.{index+2}", index+2, rng.randbytes(32).hex(), 1-old.slot)
        for journal in (Journal(old, Stage.STABLE),
                        Journal(old, Stage.PREPARED, new),
                        Journal(old, Stage.APPROVED, new)):
            records.append(codec.encode(journal))
    for record in records[:3]:
        for bit in range(codec.SIZE * 8):
            changed = bytearray(record)
            changed[bit // 8] ^= 1 << (bit % 8)
            records.append(bytes(changed))
        for offset in (0, 4, 5, 6, 7, 14, 15, 16, 62, 63, 64):
            for value in (0, 1, 2, 255):
                payload = bytearray(record[:-4])
                payload[offset] = value
                records.append(bytes(payload) + zlib.crc32(payload).to_bytes(4, "little"))
    return records


def expected(records):
    """Use independent Python decode/encode to establish exact expected bytes."""
    result = bytearray()
    for record in records:
        try:
            journal = codec.decode(record)
        except ValueError:
            result.extend(b"N")
        else:
            result.extend(b"Y" + codec.encode(journal))
    return result


def main():
    """Compile the production codec and compare all fixture results."""
    with tempfile.TemporaryDirectory(prefix="pw-journal-native-") as directory:
        exe = pathlib.Path(directory) / "fixture"
        subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", "-UNDEBUG", "-Icomponents/ota_reliability/include",
                        "components/ota_reliability/ota_journal.cpp",
                        "tests/ota_journal_native_fixture.cpp", "-o", str(exe)],
                       cwd=ROOT, check=True, timeout=30)
        records = fixtures()
        result = subprocess.run([str(exe)], input=b"".join(records),
                                capture_output=True, check=True, timeout=30)
        assert result.stdout == expected(records), "C++/Python record mismatch"
        print(f"OTA journal C++/Python parity: PASS ({len(records)} records)")


if __name__ == "__main__":
    main()
