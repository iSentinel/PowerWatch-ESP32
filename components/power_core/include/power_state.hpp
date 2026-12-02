#pragma once

#include <array>
#include <cstdint>
#include <cmath>

namespace powerwatch {

// Development measurement envelope, not an alarm/safety threshold.
constexpr double max_measured_voltage=400.0;
inline bool valid_voltage(double value) {
    return std::isfinite(value) && value>=0 && value<=max_measured_voltage;
}

enum class MainsState { unknown, present, partial, absent };
struct Phase {
    float volts = 0;
    bool valid = false;
};
struct Observation {
    std::array<Phase, 3> phases{};
    std::uint64_t observed_ms = 0;
    bool received = false;
};

// A pure classifier: no network failure is treated as an outage.
// Threshold is explicit; policy and debouncing belong to the outage engine.
MainsState classify(const Observation& observation, std::uint64_t now_ms,
                    std::uint64_t max_age_ms, float absence_threshold);

}
