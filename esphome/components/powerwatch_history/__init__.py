"""Enable the onboard SDMMC logger for the non-touch LCD-1.47."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import esp32, text_sensor
from esphome.const import CONF_ID
from esphome.types import ConfigType

DEPENDENCIES = ["esp32", "powerwatch_monitor"]
AUTO_LOAD = ["text_sensor"]

ns = cg.esphome_ns.namespace("powerwatch_history")
History = ns.class_("History", cg.PollingComponent)
CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(History),
        cv.Required("status"): text_sensor.text_sensor_schema(),
    }
).extend(cv.polling_component_schema("5s"))


async def to_code(config: ConfigType) -> None:
    """Keep filesystem dependencies out of the GEEK build."""
    esp32.require_fatfs()
    esp32.require_vfs_dir()
    for name in (
        "esp_driver_sdmmc",
        "sdmmc",
        "wear_levelling",
        "esp_driver_sdspi",
    ):
        esp32.include_builtin_idf_component(name)
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_status(await text_sensor.new_text_sensor(config["status"])))
