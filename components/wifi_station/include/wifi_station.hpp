#pragma once
#include "esp_err.h"
#include "settings_policy.hpp"
#include <cstdint>

namespace powerwatch {
// No radio unless schema, opt-in and local credentials are valid.
// Provisioning writes are intentionally not provided in this increment.
esp_err_t start_station_if_configured(SettingsState state);
// Fresh local STA/IP readiness, not Internet reachability.
bool station_ready();
}
