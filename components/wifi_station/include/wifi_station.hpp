#pragma once
#include "esp_err.h"
#include "settings_policy.hpp"
#include <cstdint>
#include <array>

namespace powerwatch {
// No radio unless schema, opt-in and local credentials are valid.
// Provisioning writes are intentionally not provided in this increment.
esp_err_t start_station_if_configured(SettingsState state);
// Fresh local STA/IP readiness, not Internet reachability.
bool station_ready();
// Requires a fresh association and a same-subnet private unicast target.
bool station_local_target(const std::array<std::uint8_t, 4>& target);
// True after the Wi-Fi worker stopped on a driver error. It does not retry
// by itself, so the supervisor restarts the device.
bool station_stopped();
}
