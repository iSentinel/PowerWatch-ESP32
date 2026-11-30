#pragma once

#include <array>
#include <cstdint>

namespace powerwatch {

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
