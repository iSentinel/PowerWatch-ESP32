#pragma once
#include "power_state.hpp"

namespace powerwatch {
enum class SupplyChange { none, baseline, transition, unknown };
struct SupplyEvent {
    SupplyChange change = SupplyChange::none;
    MainsState previous = MainsState::unknown;
    MainsState current = MainsState::unknown;
    std::uint64_t observed_ms = 0;
    bool continuity_lost = false;
};

// Deliberately conservative: missing data never establishes a power outage.
// After an observation gap, establish a new baseline without a fabricated edge.
class OutagePolicy {
public:
    static constexpr unsigned confirmations = 3;
    static constexpr std::uint64_t freshness_ms = 15000;
    static constexpr std::uint64_t min_spacing_ms = 1000;

    SupplyEvent observe(const Observation& observation, std::uint64_t now,
                        float threshold) {
        if (seen_ && now < last_now_) return {};
        last_now_ = now;
        if (seen_ && now - last_sample_ > freshness_ms) {
            const auto expired = invalidate(now);
            // Never hide loss of continuity; caller must submit a new sample.
            if (expired.change != SupplyChange::none) return expired;
        }
        if (classify(observation, now, freshness_ms, threshold) ==
            MainsState::unknown) return invalidate(now);
        if (seen_ && (observation.observed_ms <= last_sample_ ||
            observation.observed_ms - last_sample_ < min_spacing_ms)) return {};
        seen_ = true;
        last_sample_ = observation.observed_ms;
        const auto value = classify(observation, now, freshness_ms, threshold);
        if (value != candidate_) {
            candidate_ = value;
            count_ = 0;
        }
        if (count_ < confirmations) ++count_;
        if (count_ != confirmations || value == stable_) return {};
        const auto previous = stable_;
        stable_ = value;
        const auto change = previous == MainsState::unknown
                            ? SupplyChange::baseline : SupplyChange::transition;
        const bool lost = continuity_lost_;
        continuity_lost_ = false;
        return {change, previous, stable_, now, lost};
    }

    SupplyEvent tick(std::uint64_t now) {
        if (now < last_now_) return {};
        last_now_ = now;
        if (!seen_ || now - last_sample_ > freshness_ms) return invalidate(now);
        return {};
    }

    MainsState state() const { return stable_; }

private:
    SupplyEvent invalidate(std::uint64_t now) {
        count_ = 0;
        candidate_ = MainsState::unknown;
        const auto previous = stable_;
        stable_ = MainsState::unknown;
        if (previous == MainsState::unknown) return {};
        continuity_lost_ = true;
        return {SupplyChange::unknown, previous, stable_, now, true};
    }

    MainsState stable_ = MainsState::unknown, candidate_ = MainsState::unknown;
    unsigned count_ = 0;
    std::uint64_t last_sample_ = 0, last_now_ = 0;
    bool seen_ = false, continuity_lost_ = false;
};
}
