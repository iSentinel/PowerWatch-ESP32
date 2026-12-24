#pragma once
#include "heartbeat_policy.hpp"
#include "telegram_lifecycle.hpp"
#include <algorithm>

namespace powerwatch {
// Rules for the "I am alive" signal to Healthchecks.io. The service warns the
// owner when the signal stops, so it also covers a board without power,
// Wi-Fi or internet, which cannot report anything itself.
constexpr std::uint64_t health_period_ms = 5 * 60 * 1000;
constexpr std::uint64_t health_retry_ms = HeartbeatThrottle::minimum_ms;

// A power cut is normal work, not a fault. A Telegram bot that should work
// and does not is a fault: the board can no longer tell about a power cut.
class TelegramHealth {
public:
    // Time to start after a boot, or to come back after a pause. Until it is
    // over, no signal is sent: it is not known yet if there is a fault.
    static constexpr std::uint64_t start_ms = 10 * 60 * 1000;

    // expected: the owner has turned the bot on. False is always healthy.
    // stuck: the task of the bot has not moved for a long time.
    // now: milliseconds since the boot.
    HealthSignal update(bool expected, TelegramPhase phase, bool stuck, std::uint64_t now) {
        if (!expected) return HealthSignal::healthy;
        if (stuck) return HealthSignal::unhealthy;
        switch (phase) {
        case TelegramPhase::running: worked_ms_ = now; return HealthSignal::healthy;
        case TelegramPhase::locked:
        case TelegramPhase::stopped: return HealthSignal::unhealthy;
        case TelegramPhase::disabled:  // not started yet, or the start failed
        case TelegramPhase::waiting: break;
        }
        return now - worked_ms_ < start_ms ? HealthSignal::unknown : HealthSignal::unhealthy;
    }

private:
    std::uint64_t worked_ms_ = 0;  // the bot worked at this time, 0: never
};

// Pause before the next signal. The server may ask for a longer one.
constexpr std::uint64_t health_pause_ms(bool accepted, std::uint64_t server_pause_ms) {
    return std::max(accepted ? health_period_ms : health_retry_ms, server_pause_ms);
}
}  // namespace powerwatch
