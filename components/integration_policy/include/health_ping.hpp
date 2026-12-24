#pragma once
#include "heartbeat_policy.hpp"
#include <algorithm>

namespace powerwatch {
// Rules for the "I am alive" signal to Healthchecks.io. The service warns the
// owner when the signal stops, so it also covers a board without power,
// Wi-Fi or internet, which cannot report anything itself.
constexpr std::uint64_t health_period_ms = 5 * 60 * 1000;
constexpr std::uint64_t health_retry_ms = HeartbeatThrottle::minimum_ms;

// A power cut is normal work, not a fault. A stopped Telegram bot is a fault:
// the board runs but can no longer tell anyone about a power cut.
constexpr HealthSignal health_signal(bool telegram_stopped) {
    return telegram_stopped ? HealthSignal::unhealthy : HealthSignal::healthy;
}

// Pause before the next signal. The server may ask for a longer one.
constexpr std::uint64_t health_pause_ms(bool accepted, std::uint64_t server_pause_ms) {
    return std::max(accepted ? health_period_ms : health_retry_ms, server_pause_ms);
}
}  // namespace powerwatch
