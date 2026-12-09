#pragma once
#include "bound_measurement.hpp"
#include "paired_ping.hpp"
#include "shelly_health.hpp"
#include "dispatch.hpp"

namespace powerwatch {
struct HybridConfig {
    bool enabled = false;
    bool direct_mains_verified = false;
    bool reference_independent = false;
    IPv4 meter{}, reference{};
    std::string_view power_check_uuid{};
};

inline ShellyHealth hybrid_health(const HybridConfig& c, BoundMeasurement meter,
                                  PairedPingSnapshot pair,std::uint64_t now,
                                  bool network) {
    if (!c.enabled || !network || !pair_valid(c.meter,c.reference) ||
        meter.target!=c.meter || pair.meter!=c.meter ||
        pair.reference!=c.reference || meter.snapshot.locked || pair.locked)
        return ShellyHealth::unknown;
    meter.snapshot=fresh_measurement(meter.snapshot,now,network);
    pair=fresh_pair(pair,now,network);
    const auto& sample=meter.snapshot.observation;
    const auto measured=classify(sample,now,OutagePolicy::freshness_ms,30.0F);
    // Fresh RPC response with invalid or changing readings is not evidence
    // of an outage. Never override it using a lagging ping classification.
    if (sample.received && (measured==MainsState::unknown ||
        measured!=meter.snapshot.state)) return ShellyHealth::unknown;
    return shelly_health({true,c.direct_mains_verified,c.reference_independent,
        network,measured,pair.meter_state,pair.reference_state});
}

// Diagnostic reason only: no publication, delivery acknowledgement or
// change to the existing power-check policy is implied.
enum class AvailabilityReason {
    unavailable, network_lost, awaiting_measurement, invalid_measurement,
    pending_confirmation, meter_unreachable, suspected_outage,
    measured_present, measured_partial, measured_absent
};

inline AvailabilityReason availability_reason(const HybridConfig& c,
    BoundMeasurement meter,PairedPingSnapshot pair,std::uint64_t now,bool network) {
    using R=AvailabilityReason;
    if (!c.enabled || !pair_valid(c.meter,c.reference) ||
        meter.target!=c.meter || pair.meter!=c.meter ||
        pair.reference!=c.reference || meter.snapshot.locked || pair.locked)
        return R::unavailable;
    if (!network) return R::network_lost;
    const auto health=hybrid_health(c,meter,pair,now,true);
    switch (health) {
    case ShellyHealth::measured_present: return R::measured_present;
    case ShellyHealth::measured_partial: return R::measured_partial;
    case ShellyHealth::measured_absent: return R::measured_absent;
    case ShellyHealth::suspected_outage: return R::suspected_outage;
    default: break;
    }
    const auto snapshot=fresh_measurement(meter.snapshot,now,true);
    if (snapshot.observation.received) {
        const auto measured=classify(snapshot.observation,now,
                                     OutagePolicy::freshness_ms,30.0F);
        return measured==MainsState::unknown?R::invalid_measurement:
                                             R::pending_confirmation;
    }
    const auto fresh=fresh_pair(pair,now,true);
    if (fresh.meter_state==PingState::unreachable &&
        fresh.reference_state==PingState::reachable) return R::meter_unreachable;
    return R::awaiting_measurement;
}

// Dedicated power check only. No token/URL from the observed devices.
inline DispatchSettings power_check_settings(const HybridConfig& c,
                                               ShellyHealth health) {
    DispatchSettings out{};
    out.health=power_health_signal(health);
    out.healthchecks=c.enabled && uuid_valid(c.power_check_uuid) &&
                     out.health!=HealthSignal::unknown;
    if (out.healthchecks) out.uuid=c.power_check_uuid;
    return out;
}
}
