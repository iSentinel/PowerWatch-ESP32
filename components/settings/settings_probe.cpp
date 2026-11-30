#include "settings_probe.hpp"
#include "nvs.h"
#include "nvs_flash.h"

namespace powerwatch {
SettingsProbe probe_settings() {
    SettingsProbe probe{};
    // Never erase NVS automatically, even if initialization fails.
    probe.result = nvs_flash_init();
    if (probe.result != ESP_OK) return probe;
    nvs_handle_t handle{};
    probe.result = nvs_open("powerwatch", NVS_READONLY, &handle);
    if (probe.result == ESP_ERR_NVS_NOT_FOUND) {
        probe.state = settings_state(true, false, 0);
        probe.result = ESP_OK;
        return probe;
    }
    if (probe.result != ESP_OK) return probe;
    std::uint32_t version = 0;
    probe.result = nvs_get_u32(handle, "schema", &version);
    nvs_close(handle);
    if (probe.result == ESP_ERR_NVS_NOT_FOUND) {
        probe.state = settings_state(true, false, 0);
        probe.result = ESP_OK;
    } else if (probe.result == ESP_OK) {
        probe.state = settings_state(true, true, version);
    }
    return probe;
}
}
