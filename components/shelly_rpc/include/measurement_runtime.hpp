#pragma once
#include "voltage_level.hpp"
#include "outage_policy.hpp"
#include <limits>

namespace powerwatch {
// Volatile latest event, not a durable queue. Consumers detect skipped
// events by sequence number and must never infer an edge from a gap.
struct MeasurementEventSnapshot {
    SupplyEvent event{};
    std::uint64_t sequence = 0;
};

struct MeasurementSnapshot {
    Observation observation{};
    MainsState state = MainsState::unknown;
    std::uint64_t published_ms = 0;
    bool locked = false;
    MeasurementEventSnapshot last_event{};
};

inline MeasurementSnapshot fresh_measurement(MeasurementSnapshot s,
                                            std::uint64_t now, bool admitted) {
    if (!admitted || s.locked || now < s.published_ms ||
        now - s.published_ms > 4000 || !s.observation.received ||
        now < s.observation.observed_ms ||
        now - s.observation.observed_ms > OutagePolicy::freshness_ms) {
        s.observation = {};
        s.state = MainsState::unknown;
    }
    return s;
}

// Single synchronous owner. Fixed threshold and cadence for this increment.
class MeasurementRuntime {
public:
    static constexpr std::uint64_t interval_ms = 5000;

    bool begin(std::uint64_t now, bool admitted) {
        if (now < last_now_ || locked_ || active_) return false;
        last_now_ = now;
        if (!admitted) {
            invalidate(now);
            return false;
        }
        const auto expired = policy_.tick(now);
        if (expired.change != SupplyChange::none) latest_ = {};
        record(expired);
        if (locked_ || now < due_) return false;
        active_ = true;
        started_ = now;
        return true;
    }

    SupplyEvent finish(Observation observation, bool success, bool cleanup,
                       std::uint64_t now, bool admitted) {
        if (!active_ || locked_ || now < last_now_) return {};
        active_ = false;
        last_now_ = now;
        locked_ = !cleanup;
        due_ = now > std::numeric_limits<std::uint64_t>::max() - interval_ms
               ? std::numeric_limits<std::uint64_t>::max() : now + interval_ms;
        if (!success || !cleanup || !admitted || !observation.received ||
            observation.observed_ms < started_ || observation.observed_ms > now ||
            now - started_ >= 3000) return invalidate(now);
        latest_ = observation;
        return record(policy_.observe(observation, now, VoltageLimits{}.absent));
    }

    MeasurementSnapshot snapshot(std::uint64_t now) const {
        return {latest_, policy_.state(), now, locked_, event_};
    }
    bool locked() const { return locked_; }

private:
    SupplyEvent invalidate(std::uint64_t now) {
        latest_ = {};
        return record(policy_.observe({}, now, VoltageLimits{}.absent));
    }
    SupplyEvent record(SupplyEvent event) {
        if (event.change == SupplyChange::none) return event;
        if (event_.sequence == std::numeric_limits<std::uint64_t>::max()) {
            locked_ = true;
            latest_ = {};
            return {};
        }
        event_ = {event, event_.sequence + 1};
        return event;
    }

    OutagePolicy policy_{};
    MeasurementEventSnapshot event_{};
    Observation latest_{};
    std::uint64_t last_now_ = 0, due_ = 0, started_ = 0;
    bool locked_ = false, active_ = false;
};
}
