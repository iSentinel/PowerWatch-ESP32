#pragma once
#include "shelly_decode.hpp"
#include "icmp_packet.hpp"
#include <atomic>
#include <string_view>
#include "esp_err.h"

namespace powerwatch {
struct ShellyResult {
    ShellyReading reading{};
    esp_err_t error = ESP_FAIL;
    int status = 0;
    bool cleanup_ok = true;
};

struct ShellyAuth {
    std::string_view realm{}, password{};
    bool required = false;
};

// Single owner, fixed LAN GET. If required, challenge and response are
// mandatory; never pass raw credentials to SDK or fall back to Basic.
ShellyResult read_shelly(const IPv4& target, bool opt_in,
                         const std::atomic_bool& cancel, ShellyAuth auth = {});
}
