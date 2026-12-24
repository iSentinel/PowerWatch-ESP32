#pragma once
#include "power_state.hpp"
#include "voltage_level.hpp"

namespace powerwatch {
// Decides when a voltage outside the limits deserves a new channel message.
// An edit of the old message makes no sound, so nobody would notice it.
// The times are the same as in Shelly Voltage Telegram.
class VoltageAlert {
public:
    static constexpr std::uint64_t start_ms = 15000;       // ignore shorter jumps
    static constexpr std::uint64_t end_ms = 30000;         // normal again for this long
    static constexpr std::uint64_t pause_ms = 10 * 60000;  // between two alerts
    static constexpr float margin = 3;  // volts inside the limits to count as normal again

    // reading: the latest confirmed reading, not received when there is none.
    // Returns true once for every alert.
    bool update(const Observation& reading, const VoltageLimits& limits, std::uint64_t now_ms) {
        if (!reading.received) {
            changing_ = false;  // unknown voltage neither starts nor ends an alert
            return false;
        }
        if (outside(reading, active_ ? narrower(limits) : limits) == active_) {
            changing_ = false;
            return false;
        }
        if (!changing_) {
            changing_ = true;
            since_ms_ = now_ms;
        }
        if (now_ms - since_ms_ < (active_ ? end_ms : start_ms)) return false;
        if (!active_ && alerted_ && now_ms - alert_ms_ < pause_ms) return false;
        active_ = !active_;
        changing_ = false;
        if (!active_) return false;
        alerted_ = true;
        alert_ms_ = now_ms;
        return true;
    }

private:
    static VoltageLimits narrower(VoltageLimits limits) {
        limits.low += margin;
        limits.high -= margin;
        return limits;
    }
    // A phase without power is not a voltage problem: it has its own message.
    static bool outside(const Observation& reading, const VoltageLimits& limits) {
        for (const auto& phase : reading.phases) {
            const auto level = voltage_level(phase.volts, phase.valid, limits);
            if (level == VoltageLevel::low || level == VoltageLevel::high) return true;
        }
        return false;
    }

    bool active_ = false;    // an alert was sent and the voltage is not normal yet
    bool changing_ = false;  // the voltage has crossed the limits since since_ms_
    bool alerted_ = false;
    std::uint64_t since_ms_ = 0, alert_ms_ = 0;
};
}  // namespace powerwatch
