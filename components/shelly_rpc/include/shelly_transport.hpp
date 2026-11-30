#pragma once
#include "shelly_decode.hpp"
#include "icmp_packet.hpp"
#include <atomic>
#include "esp_err.h"

namespace powerwatch {
struct ShellyResult {
    ShellyReading reading{};
    esp_err_t error = ESP_FAIL;
    int status = 0;
    bool cleanup_ok = true;
};

// Only explicit opt-in to unauthenticated LAN HTTP is implemented.
// One owner; no credentials, retries, discovery or control commands.
ShellyResult read_shelly(const IPv4& target, bool opt_in,
                         const std::atomic_bool& cancel);
}
