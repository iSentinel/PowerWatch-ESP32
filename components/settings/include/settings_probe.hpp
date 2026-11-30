#pragma once

#include "settings_policy.hpp"
#include "esp_err.h"

namespace powerwatch {
struct SettingsProbe {
    SettingsState state = SettingsState::unavailable;
    esp_err_t result = ESP_FAIL;
};
SettingsProbe probe_settings();
}
