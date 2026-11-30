#pragma once
#include "heartbeat_policy.hpp"
#include "ping_policy.hpp"
#include "power_state.hpp"

namespace powerwatch {
enum class ShellyHealth {
    unknown, measured_present, measured_partial, measured_absent,
    suspected_outage
};

struct ShellyHealthInput {
    bool opt_in = false;
    bool direct_mains_verified = false;
    bool reference_independent = false;
    bool network_ready = false;
    // Already freshness-qualified, target-bound, confirmed observations.
    MainsState measured = MainsState::unknown;
    PingState meter = PingState::unknown;
    PingState reference = PingState::unknown;
};

constexpr ShellyHealth shelly_health(const ShellyHealthInput& in) {
    if (!in.opt_in || !in.network_ready) return ShellyHealth::unknown;
    switch (in.measured) {
    case MainsState::present: return ShellyHealth::measured_present;
    case MainsState::partial: return ShellyHealth::measured_partial;
    case MainsState::absent: return ShellyHealth::measured_absent;
    default: break;
    }
    if (in.direct_mains_verified && in.reference_independent &&
        in.meter == PingState::unreachable && in.reference == PingState::reachable)
        return ShellyHealth::suspected_outage;
    return ShellyHealth::unknown;
}

// This is a dedicated power-availability check, NOT device liveness.
// Never use inferred state as a voltage observation or SvitloBot heartbeat.
constexpr HealthSignal power_health_signal(ShellyHealth state) {
    switch (state) {
    case ShellyHealth::measured_present: return HealthSignal::healthy;
    case ShellyHealth::measured_partial:
    case ShellyHealth::measured_absent:
    case ShellyHealth::suspected_outage: return HealthSignal::unhealthy;
    default: return HealthSignal::unknown;
    }
}
}
