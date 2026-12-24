#pragma once
#include "power_state.hpp"
#include "voltage_level.hpp"
#include <algorithm>

namespace powerwatch {
// Decides when a voltage outside the limits deserves a new channel message.
// An edit of the old message makes no sound, so nobody would notice it.
// The times are the same as in Shelly Voltage Telegram.
class VoltageAlert {
public:
    static constexpr std::uint64_t start_ms = 15000;       // ignore shorter jumps
    static constexpr std::uint64_t end_ms = 30000;         // normal again for this long
    static constexpr std::uint64_t pause_ms = 10 * 60000;  // between two alerts
    // Volts inside the limits to count as normal again, less when the limits
    // are close together.
    static constexpr float margin = 3;

    VoltageAlert() = default;
    explicit VoltageAlert(std::uint64_t pause) : pause_(pause) {}

    // The voltage is outside the limits, after the delays above.
    bool active() const { return active_; }
    // The voltage is outside the limits, but not yet for long enough.
    bool starting() const { return !active_ && changing_; }

    // reading: the latest confirmed reading, not received when there is none.
    // Returns true once for every alert.
    bool update(const Observation& reading, const VoltageLimits& limits, std::uint64_t now_ms) {
        const auto range = check(reading, active_ ? narrower(limits) : limits);
        // An unknown voltage neither starts nor ends an alert.
        if (range == Range::unknown || (range == Range::outside) == active_) {
            changing_ = false;
            return false;
        }
        if (!changing_) {
            changing_ = true;
            since_ms_ = now_ms;
        }
        if (now_ms - since_ms_ < (active_ ? end_ms : start_ms)) return false;
        if (!active_ && alerted_ && now_ms - alert_ms_ < pause_) return false;
        active_ = !active_;
        changing_ = false;
        if (!active_) return false;
        alerted_ = true;
        alert_ms_ = now_ms;
        return true;
    }

private:
    enum class Range { unknown, inside, outside };

    static VoltageLimits narrower(VoltageLimits limits) {
        const float step = std::min(margin, (limits.high - limits.low) / 4);
        limits.low += step;
        limits.high -= step;
        return limits;
    }
    // One bad phase is enough for "outside", but "inside" needs all three
    // values. A phase without power has its own message and is left out.
    static Range check(const Observation& reading, const VoltageLimits& limits) {
        if (!reading.received) return Range::unknown;
        auto range = Range::inside;
        for (const auto& phase : reading.phases) {
            const auto level = voltage_level(phase.volts, phase.valid, limits);
            if (level == VoltageLevel::low || level == VoltageLevel::high) return Range::outside;
            if (level == VoltageLevel::invalid) range = Range::unknown;
        }
        return range;
    }

    std::uint64_t pause_ = pause_ms;
    bool active_ = false;    // an alert was sent and the voltage is not normal yet
    bool changing_ = false;  // the voltage has crossed the limits since since_ms_
    bool alerted_ = false;
    std::uint64_t since_ms_ = 0, alert_ms_ = 0;
};
}  // namespace powerwatch
