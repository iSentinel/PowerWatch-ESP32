#pragma once
#include "icmp_packet.hpp"
#include "esp_err.h"

namespace powerwatch {
// Start a short task that waits for Wi-Fi, starts network time (SNTP)
// and then the Telegram worker for the given Shelly meter.
esp_err_t start_telegram_when_online(const IPv4& meter);
}
