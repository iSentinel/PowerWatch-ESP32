"""ESPHome component: Shelly polling, power state and Telegram posts.

The work is done by the tested modules from the ``components`` folder of
this repository. This file checks the YAML settings and passes them on.
"""

import re
from collections.abc import Callable
from pathlib import Path

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import esp32, sensor, text_sensor
from esphome.const import (
    CONF_ID,
    CONF_PASSWORD,
    DEVICE_CLASS_VOLTAGE,
    STATE_CLASS_MEASUREMENT,
    UNIT_VOLT,
)
from esphome.types import ConfigType

DEPENDENCIES = ["display", "esp32", "font", "time", "wifi"]
AUTO_LOAD = ["sensor", "text_sensor"]

CONF_ADMINS = "admins"
CONF_CHAT_ID = "chat_id"
CONF_DAY_REPORT = "day_report"
CONF_DEVICE_ID = "device_id"
CONF_DIRECT_MAINS_VERIFIED = "direct_mains_verified"
CONF_HEALTHCHECKS_UUID = "healthchecks_uuid"
CONF_ON_HEALTHY = "on_healthy"
CONF_OUTAGE_GROUP = "outage_group"
CONF_POWER_STATE = "power_state"
CONF_QUIET_HOURS = "quiet_hours"
CONF_REFERENCE_INDEPENDENT = "reference_independent"
CONF_REFERENCE_IP = "reference_ip"
CONF_SHELLY = "shelly"
CONF_SHELLY_IP = "ip"
CONF_TELEGRAM = "telegram"
CONF_TOKEN = "token"
CONF_VOLTAGE_HIGH = "voltage_high"
CONF_VOLTAGE_LOW = "voltage_low"
VOLTAGES = ("voltage_l1", "voltage_l2", "voltage_l3")

# Same limits as in tools/telegram_profile.py.
MAX_TELEGRAM_ID = (1 << 52) - 1
MAX_ADMINS = 4
TOKEN_FORMAT = re.compile(r"[1-9][0-9]{0,15}:[A-Za-z0-9_-]+")
GROUP_FORMAT = re.compile(r"[1-9][0-9]?\.[0-9]")
QUIET_FORMAT = re.compile(r"([01]?[0-9]|2[0-3])-([01]?[0-9]|2[0-3])")
UUID_FORMAT = re.compile(r"[0-9a-fA-F]{8}(-[0-9a-fA-F]{4}){3}-[0-9a-fA-F]{12}")
TIME_FORMAT = re.compile(r"([01]?[0-9]|2[0-3]):[0-5][0-9]")
SHARED_CODE = Path(__file__).parents[2] / "idf" / "powerwatch_shared"

monitor_ns = cg.esphome_ns.namespace("powerwatch_monitor")
PowerWatchMonitor = monitor_ns.class_("PowerWatchMonitor", cg.PollingComponent)


def bot_token(value: str) -> str:
    """Check that the text looks like a Telegram bot token."""
    value = cv.string_strict(value)
    if len(value) > 128 or not TOKEN_FORMAT.fullmatch(value):
        raise cv.Invalid("Expected a bot token such as 123456:ABC-def")
    return value


def chat_id(value: int) -> int:
    """Check a channel or group ID. Telegram makes these negative."""
    return cv.int_range(min=-MAX_TELEGRAM_ID, max=-1)(value)


def empty_or(pattern: re.Pattern, expected: str) -> Callable[[str], str]:
    """Return a check for a text that may be empty to turn a feature off."""

    def check(value: str) -> str:
        """Return the text, or stop the build when it looks wrong."""
        value = cv.string_strict(value)
        if value and not pattern.fullmatch(value):
            raise cv.Invalid(f'Expected {expected}, or "" for none')
        return value

    return check


def different_devices(config: ConfigType) -> ConfigType:
    """Reject the Shelly itself as the reference device."""
    if config[CONF_SHELLY][CONF_SHELLY_IP] == config[CONF_REFERENCE_IP]:
        raise cv.Invalid(
            "The reference device must not be the Shelly itself",
            [CONF_REFERENCE_IP],
        )
    return config


def low_below_high(config: ConfigType) -> ConfigType:
    """Reject limits that leave no normal voltage between them."""
    if config[CONF_VOLTAGE_LOW] >= config[CONF_VOLTAGE_HIGH]:
        raise cv.Invalid(
            "voltage_low must be below voltage_high", [CONF_VOLTAGE_LOW]
        )
    return config


# Facts about the installation that only the owner can check. The firmware
# cannot detect them, so both are "false" until the owner says otherwise.
INSTALLATION_SCHEMA = {
    cv.Optional(CONF_DIRECT_MAINS_VERIFIED, default=False): cv.boolean,
    cv.Optional(CONF_REFERENCE_INDEPENDENT, default=False): cv.boolean,
}

# Voltage outside these limits is marked as low or high. The defaults are
# 230 V plus or minus 10 %. Below 30 V a phase counts as having no power,
# and above 400 V a reading counts as an error.
LIMITS_SCHEMA = {
    cv.Optional(CONF_VOLTAGE_LOW, default="207V"): cv.All(
        cv.voltage, cv.Range(min=30, min_included=False)
    ),
    cv.Optional(CONF_VOLTAGE_HIGH, default="253V"): cv.All(
        cv.voltage, cv.Range(max=400)
    ),
}

# Internet services that the board can do without. Empty means off.
SERVICES_SCHEMA = {
    cv.Optional(CONF_OUTAGE_GROUP, default=""): empty_or(
        GROUP_FORMAT, 'a group such as "1.1"'
    ),
    cv.Optional(CONF_HEALTHCHECKS_UUID, default=""): cv.sensitive(
        empty_or(UUID_FORMAT, "the UUID of a check")
    ),
}


def quiet_hours(value: str) -> str:
    """Check the hours without sound, for example "23-7"."""
    value = empty_or(QUIET_FORMAT, 'hours such as "23-7"')(value)
    if value and len({int(hour) for hour in value.split("-")}) == 1:
        raise cv.Invalid("The first and the last hour must differ")
    return value


SHELLY_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_SHELLY_IP): cv.ipv4address,
        cv.Required(CONF_DEVICE_ID): cv.All(
            cv.string_strict, cv.Length(min=1, max=96)
        ),
        cv.Required(CONF_PASSWORD): cv.sensitive(
            cv.All(cv.string_strict, cv.Length(min=1, max=128))
        ),
    }
)

TELEGRAM_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_TOKEN): cv.sensitive(bot_token),
        cv.Required(CONF_CHAT_ID): chat_id,
        cv.Optional(CONF_ADMINS, default=[]): cv.All(
            cv.ensure_list(cv.int_range(min=1, max=MAX_TELEGRAM_ID)),
            cv.Length(max=MAX_ADMINS),
        ),
        cv.Optional(CONF_QUIET_HOURS, default=""): quiet_hours,
        cv.Optional(CONF_DAY_REPORT, default=""): empty_or(
            TIME_FORMAT, 'a time such as "22:55"'
        ),
    }
)

VOLTAGE_SCHEMA = sensor.sensor_schema(
    unit_of_measurement=UNIT_VOLT,
    accuracy_decimals=1,
    device_class=DEVICE_CLASS_VOLTAGE,
    state_class=STATE_CLASS_MEASUREMENT,
)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(PowerWatchMonitor),
            cv.Required(CONF_SHELLY): SHELLY_SCHEMA,
            cv.Required(CONF_REFERENCE_IP): cv.ipv4address,
            **INSTALLATION_SCHEMA,
            **LIMITS_SCHEMA,
            **SERVICES_SCHEMA,
            cv.Optional(CONF_TELEGRAM): TELEGRAM_SCHEMA,
            cv.Optional(CONF_POWER_STATE): text_sensor.text_sensor_schema(),
            cv.Optional(CONF_ON_HEALTHY): automation.validate_automation({}),
            **{cv.Optional(key): VOLTAGE_SCHEMA for key in VOLTAGES},
        }
    ).extend(cv.polling_component_schema("1s")),
    different_devices,
    low_below_high,
)


def ip_bytes(address: object) -> cg.ArrayInitializer:
    """Turn 192.168.1.10 into the four numbers used by the C++ code."""
    return cg.ArrayInitializer(
        *(int(part) for part in str(address).split("."))
    )


def add_shared_code() -> None:
    """Compile the shared modules and enable what they need in ESP-IDF."""
    esp32.add_idf_component(name="powerwatch_shared", path=str(SHARED_CODE))
    esp32.request_http_client()
    esp32.require_certificate_bundle()


def add_telegram(var: cg.MockObj, telegram: ConfigType) -> None:
    """Pass on the bot, its admins and the times for messages."""
    cg.add(var.set_telegram(telegram[CONF_TOKEN], telegram[CONF_CHAT_ID]))
    for admin in telegram[CONF_ADMINS]:
        cg.add(var.add_telegram_admin(admin))
    if quiet := telegram[CONF_QUIET_HOURS]:
        start, end = quiet.split("-")
        cg.add(var.set_quiet_hours(int(start), int(end)))
    if report := telegram[CONF_DAY_REPORT]:
        hour, minute = report.split(":")
        cg.add(var.set_day_report(int(hour) * 60 + int(minute)))


async def add_sensors(var: cg.MockObj, config: ConfigType) -> None:
    """Create the voltage and power state sensors named in the settings."""
    for index, key in enumerate(VOLTAGES):
        if key in config:
            voltage = await sensor.new_sensor(config[key])
            cg.add(var.set_voltage_sensor(index, voltage))
    if CONF_POWER_STATE in config:
        state = await text_sensor.new_text_sensor(config[CONF_POWER_STATE])
        cg.add(var.set_power_state_sensor(state))


async def to_code(config: ConfigType) -> None:
    """Generate the C++ setup code from the checked settings."""
    add_shared_code()
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    shelly = config[CONF_SHELLY]
    cg.add(
        var.set_shelly(
            ip_bytes(shelly[CONF_SHELLY_IP]),
            shelly[CONF_DEVICE_ID],
            shelly[CONF_PASSWORD],
        )
    )
    cg.add(var.set_reference(ip_bytes(config[CONF_REFERENCE_IP])))
    cg.add(
        var.set_installation(
            config[CONF_DIRECT_MAINS_VERIFIED],
            config[CONF_REFERENCE_INDEPENDENT],
        )
    )
    cg.add(
        var.set_voltage_limits(
            config[CONF_VOLTAGE_LOW], config[CONF_VOLTAGE_HIGH]
        )
    )
    cg.add(var.set_outage_group(config[CONF_OUTAGE_GROUP]))
    cg.add(var.set_healthchecks(config[CONF_HEALTHCHECKS_UUID]))

    if CONF_TELEGRAM in config:
        add_telegram(var, config[CONF_TELEGRAM])

    await add_sensors(var, config)
    for conf in config.get(CONF_ON_HEALTHY, []):
        await automation.build_callback_automation(
            var, "add_on_healthy_callback", [], conf
        )
