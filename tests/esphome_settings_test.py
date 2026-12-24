"""Check the rules for the ESPHome settings of the monitor.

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

LIMITS = ("voltage_low", "voltage_high")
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


def read_settings(names: tuple[str, ...], **changes: object) -> list:
    """Return the named settings after the full check of all settings."""
    config = monitor.CONFIG_SCHEMA({**SETTINGS, **changes})
    return [config[name] for name in names]


def read_flags(**flags: object) -> list[bool]:
    """Return both answers about the installation."""
    return read_settings(FLAGS, **flags)


def read_telegram(name: str, value: str) -> str:
    """Return one checked Telegram setting. An empty value leaves it out."""
    telegram = {"token": "123:example", "chat_id": -100}
    if value:
        telegram[name] = value
    return read_settings(("telegram",), telegram=telegram)[0][name]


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


class VoltageLimitsTest(unittest.TestCase):
    """The limits must leave room for a normal voltage."""

    def test_defaults(self) -> None:
        """Without settings the limits are 230 V plus or minus 10 %."""
        self.assertEqual(read_settings(LIMITS), [207, 253])

    def test_own_limits(self) -> None:
        """Own limits are accepted."""
        limits = {"voltage_low": "198V", "voltage_high": "242V"}
        self.assertEqual(read_settings(LIMITS, **limits), [198, 242])

    def test_wrong_limits_are_rejected(self) -> None:
        """Mixed up or impossible limits stop the build."""
        for wrong in (
            {"voltage_low": "253V", "voltage_high": "207V"},
            {"voltage_low": "230V", "voltage_high": "230V"},
            {"voltage_low": "30V"},
            {"voltage_high": "401V"},
        ):
            with self.subTest(wrong), self.assertRaises(cv.Invalid):
                read_settings(LIMITS, **wrong)


class OutageGroupTest(unittest.TestCase):
    """The group is written as on the operator's page, or left empty."""

    def test_no_group_by_default(self) -> None:
        """Without the setting there is no schedule."""
        self.assertEqual(read_settings(("outage_group",)), [""])

    def test_groups(self) -> None:
        """A group number and an empty text are accepted."""
        for group in ("1.1", "60.1", ""):
            with self.subTest(group):
                self.assertEqual(
                    read_settings(("outage_group",), outage_group=group),
                    [group],
                )

    def test_wrong_groups_are_rejected(self) -> None:
        """Anything else stops the build, also a number without quotes."""
        for group in ("GPV1.1", "1", "0.1", "1.1 ", 1.1):
            with self.subTest(group), self.assertRaises(cv.Invalid):
                read_settings(("outage_group",), outage_group=group)


class QuietHoursTest(unittest.TestCase):
    """Two different hours, or an empty text to keep the sound on."""

    def test_hours(self) -> None:
        """Hours and an empty text are accepted; the default is empty."""
        for hours in ("23-7", "0-6", "09-17", ""):
            with self.subTest(hours):
                self.assertEqual(read_telegram("quiet_hours", hours), hours)

    def test_wrong_hours_are_rejected(self) -> None:
        """Impossible or equal hours stop the build."""
        for hours in ("24-7", "23", "23:00-7:00", "7-7", "7-07"):
            with self.subTest(hours), self.assertRaises(cv.Invalid):
                read_telegram("quiet_hours", hours)


class DayReportTest(unittest.TestCase):
    """A time of the day, or an empty text for no evening message."""

    def test_times(self) -> None:
        """A time and an empty text are accepted; the default is empty."""
        for time in ("22:55", "7:05", "00:00", ""):
            with self.subTest(time):
                self.assertEqual(read_telegram("day_report", time), time)

    def test_wrong_times_are_rejected(self) -> None:
        """Anything else stops the build."""
        for time in ("24:00", "22:60", "22", "22:5"):
            with self.subTest(time), self.assertRaises(cv.Invalid):
                read_telegram("day_report", time)


class HealthchecksTest(unittest.TestCase):
    """Only the UUID is accepted, not the whole ping address."""

    UUID = "01234567-89ab-cdef-0123-456789abcdef"

    def test_off_by_default(self) -> None:
        """Without the setting the board sends no signal."""
        self.assertEqual(read_settings(("healthchecks_uuid",)), [""])

    def test_uuid(self) -> None:
        """The UUID of a check is accepted."""
        self.assertEqual(
            read_settings(("healthchecks_uuid",), healthchecks_uuid=self.UUID),
            [self.UUID],
        )

    def test_other_text_is_rejected(self) -> None:
        """An address or a cut UUID stops the build."""
        for wrong in ("https://hc-ping.com/" + self.UUID, self.UUID[:-1]):
            with self.subTest(wrong), self.assertRaises(cv.Invalid):
                read_settings(("healthchecks_uuid",), healthchecks_uuid=wrong)


if __name__ == "__main__":
    unittest.main()
