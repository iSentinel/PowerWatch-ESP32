"""Check that the ESPHome settings never confirm the installation themselves.

Needs ESPHome (esphome/requirements.txt), so the "ESPHome CI" workflow runs
it and tools/test.py does not.
"""

import sys
import unittest
from pathlib import Path

import esphome.config_validation as cv

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "esphome" / "components"))

import powerwatch_monitor as monitor  # noqa: E402

FLAGS = ("direct_mains_verified", "reference_independent")
SETTINGS = {
    "id": "monitor",
    "shelly": {
        "ip": "192.168.1.10",
        "device_id": "shellypro3em-0123456789ab",
        "password": "example",
    },
    "reference_ip": "192.168.1.1",
}


def read_flags(**flags: object) -> list[bool]:
    """Return both answers after the full check of the settings."""
    config = monitor.CONFIG_SCHEMA({**SETTINGS, **flags})
    return [config[name] for name in FLAGS]


class InstallationTest(unittest.TestCase):
    """Only an explicit "true" from the owner counts."""

    def test_missing_means_false(self) -> None:
        """Settings without the answers leave both of them off."""
        self.assertEqual(read_flags(), [False, False])

    def test_one_answer_is_not_enough(self) -> None:
        """One "true" does not switch on the other answer."""
        for name in FLAGS:
            self.assertEqual(
                read_flags(**{name: True}), [name == key for key in FLAGS]
            )

    def test_both_confirmed(self) -> None:
        """Two explicit answers are accepted."""
        self.assertEqual(
            read_flags(**dict.fromkeys(FLAGS, True)), [True, True]
        )

    def test_unclear_answer_is_rejected(self) -> None:
        """Text that is neither yes nor no stops the build."""
        with self.assertRaises(cv.Invalid):
            read_flags(direct_mains_verified="maybe")


if __name__ == "__main__":
    unittest.main()
