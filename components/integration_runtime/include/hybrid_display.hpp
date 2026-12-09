#pragma once
#include "hybrid_monitor.hpp"
#include "monitor_model.hpp"

namespace powerwatch {
// Display the same qualified evidence used by the power-check policy.
// Suspected outage must never be represented by a measured zero.
inline MonitorModel hybrid_display_model(const HybridConfig& config,
                                         BoundMeasurement meter,
                                         PairedPingSnapshot pair,
                                         std::uint64_t now,bool network) {
    auto blank=monitor_model({},MainsState::unknown,now,false,network);
    if (!config.enabled || !pair_valid(config.meter,config.reference) ||
        meter.target!=config.meter || pair.meter!=config.meter ||
        pair.reference!=config.reference || pair.locked || meter.snapshot.locked)
        return blank;
    if (availability_reason(config,meter,pair,now,network)==
        AvailabilityReason::meter_unreachable) {
        blank.status=MonitorStatus::meter_unreachable;
        return blank;
    }
    const auto health=hybrid_health(config,meter,pair,now,network);
    if (health==ShellyHealth::suspected_outage) {
        blank.status=MonitorStatus::suspected_outage;
        return blank;
    }
    const auto snapshot=fresh_measurement(meter.snapshot,now,network);
    auto model=monitor_model(snapshot.observation,snapshot.state,now,
                             !snapshot.locked,network);
    if (health==ShellyHealth::unknown && model.status!=MonitorStatus::pending)
        model.status=MonitorStatus::unknown;
    return model;
}
}
