"""Validate the GEEK flash layout without a device or SDK."""

import csv
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
FLASH_BYTES = 16 * 1024 * 1024


def read_partitions(path):
    """Return (name, type, subtype, offset, size) for each CSV row."""
    with path.open(encoding="utf-8") as stream:
        rows = csv.reader(line for line in stream if not line.startswith("#"))
        return [
            (name, kind, subtype, int(offset, 0), int(size, 0))
            for name, kind, subtype, offset, size, _ in rows
        ]


class PartitionTests(unittest.TestCase):
    """Check flash bounds, alignment, and dual-slot invariants."""

    def setUp(self):
        """Load the partition table under test."""
        self.rows = read_partitions(ROOT / "partitions.csv")

    def test_bounds_alignment_overlap(self):
        end = 0x11000  # after the partition table at 0x10000
        for name, kind, _, offset, size in self.rows:
            with self.subTest(partition=name):
                self.assertGreaterEqual(offset, end)
                self.assertGreater(size, 0)
                self.assertEqual(
                    offset % (0x10000 if kind == "app" else 0x1000), 0
                )
                self.assertEqual(size % 0x1000, 0)
                end = offset + size
                self.assertLessEqual(end, FLASH_BYTES)

    def test_ota(self):
        slots = [row for row in self.rows if row[1] == "app"]
        self.assertEqual([row[2] for row in slots], ["ota_0", "ota_1"])
        self.assertEqual(slots[0][4], slots[1][4])
        self.assertEqual(slots[0][4], 6 * 1024 * 1024)
        self.assertIn(("otadata", "data", "ota", 0x17000, 0x2000), self.rows)

    def test_names(self):
        names = [row[0] for row in self.rows]
        self.assertEqual(len(names), len(set(names)))


if __name__ == "__main__":
    unittest.main(verbosity=2)
