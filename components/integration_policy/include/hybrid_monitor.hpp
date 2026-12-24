#pragma once
#include "voltage_level.hpp"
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
    VoltageLimits limits{};  // only marks low and high voltage
};

// True when the owner has confirmed both facts about the installation.
// Without them a silent Shelly says nothing about the mains.
inline bool installation_confirmed(const HybridConfig& c) {
    return c.direct_mains_verified && c.reference_independent;
}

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
    const auto measured=classify(sample,now,OutagePolicy::freshness_ms,
                                 VoltageLimits{}.absent);
    // Fresh RPC response with invalid or changing readings is not evidence
    // of an outage. Never override it using a lagging ping classification.
    if (sample.received && (measured==MainsState::unknown ||
        measured!=meter.snapshot.state)) return ShellyHealth::unknown;
    return shelly_health({true,c.direct_mains_verified,c.reference_independent,
        network,measured,pair.meter_state,pair.reference_state});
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
