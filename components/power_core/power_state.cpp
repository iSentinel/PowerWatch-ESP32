#include "power_state.hpp"
#include <cmath>

namespace powerwatch {

MainsState classify(const Observation& observation, std::uint64_t now_ms,
                    std::uint64_t max_age_ms, float absence_threshold) {
    if (!observation.received || now_ms < observation.observed_ms ||
        now_ms - observation.observed_ms > max_age_ms ||
        !std::isfinite(absence_threshold) || absence_threshold <= 0.0F) {
        return MainsState::unknown;
    }
    unsigned live = 0;
    for (const auto& phase : observation.phases) {
        if (!phase.valid || !std::isfinite(phase.volts) || phase.volts < 0.0F) {
            return MainsState::unknown;
        }
        if (phase.volts >= absence_threshold) {
            ++live;
        }
    }
    if (live == 3) return MainsState::present;
    if (live == 0) return MainsState::absent;
    return MainsState::partial;
}

}
