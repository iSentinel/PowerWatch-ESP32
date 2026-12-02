"""Independent byte layout, corruption and semantic fixtures for OTA journal."""
from dataclasses import replace
import pathlib
import sys
import unittest
import zlib

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from ota_boot_policy import Identity, Journal, Stage
import ota_journal_codec as codec

OLD = Identity("1.2.3", 7, "ab" * 32, 0)
NEW = Identity("1.2.4", 8, "cd" * 32, 1)
STABLE = Journal(OLD, Stage.STABLE)
PREPARED = Journal(OLD, Stage.PREPARED, NEW)
APPROVED = Journal(OLD, Stage.APPROVED, NEW)


def seal(payload):
    """Independent checksum encoding for modified structural fixtures."""
    return payload + zlib.crc32(payload).to_bytes(4, "little")


class JournalCodecTests(unittest.TestCase):
    """Test host serialization only, without claims about physical durability."""
    def test_golden(self):
        old = bytes.fromhex("01000200030000000700000000000000" + "ab" * 32)
        new = bytes.fromhex("01000200040001000800000000000000" + "cd" * 32)
        for stage, code, candidate in ((STABLE, 1, bytes(48)),
                                       (PREPARED, 2, new), (APPROVED, 3, new)):
            expected = seal(b"PWOT" + bytes((1, code, 0, 0)) + old + candidate)
            self.assertEqual(codec.SIZE, 108)
            self.assertEqual(codec.encode(stage), expected)
            self.assertEqual(codec.decode(expected), stage)

    def test_single_bit_damage(self):
        for journal in (STABLE, PREPARED, APPROVED):
            data = codec.encode(journal)
            for bit in range(len(data) * 8):
                changed = bytearray(data)
                changed[bit // 8] ^= 1 << (bit % 8)
                with self.subTest(stage=journal.stage, bit=bit):
                    with self.assertRaises(ValueError):
                        codec.decode(bytes(changed))

    def test_wrong_length(self):
        data = codec.encode(STABLE)
        for value in (b"", data[:-1], data + b"\x00", bytearray(data)):
            with self.assertRaises(ValueError):
                codec.decode(value)

    def test_resealed_invalid_header(self):
        for offset, value in ((0, 0), (4, 2), (5, 0), (6, 1), (7, 1)):
            data = bytearray(codec.encode(PREPARED)[:-4])
            data[offset] = value
            with self.assertRaises(ValueError):
                codec.decode(seal(bytes(data)))

    def test_resealed_invalid_identities(self):
        for offset, value in ((14, 2), (15, 1), (16, 0), (62, 0), (63, 1),
                              (64, 7), (60, 3)):
            data = bytearray(codec.encode(PREPARED)[:-4])
            data[offset] = value
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                codec.decode(seal(bytes(data)))
        data = bytearray(codec.encode(STABLE)[:-4])
        data[56] = 1
        with self.assertRaises(ValueError):
            codec.decode(seal(bytes(data)))

    def test_invalid_journal(self):
        for journal in (replace(STABLE, candidate=NEW), replace(PREPARED, candidate=None),
                        replace(PREPARED, candidate=replace(NEW, sequence=7)),
                        replace(PREPARED, candidate=replace(NEW, sha256=OLD.sha256))):
            with self.assertRaises(ValueError):
                codec.encode(journal)

    def test_maximum_sequence(self):
        maximum = replace(NEW, sequence=(1 << 64) - 1, version="65535.65535.65535")
        value = replace(APPROVED, candidate=maximum)
        self.assertEqual(codec.decode(codec.encode(value)), value)


if __name__ == "__main__":
    unittest.main(verbosity=2)
