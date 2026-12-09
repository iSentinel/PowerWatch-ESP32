#pragma once
#include "hybrid_monitor.hpp"
#include "voltage_text.hpp"

namespace powerwatch {
// Caller owns the hybrid profile and must pass snapshots from the same
// configured meter/reference pair. No notice on missing/invalid RPC alone.
inline MeterNotice telegram_availability(const HybridConfig& config,
    BoundMeasurement meter,PairedPingSnapshot pair,std::uint64_t now,bool network) {
    switch (availability_reason(config,meter,pair,now,network)) {
    case AvailabilityReason::meter_unreachable: return MeterNotice::unreachable;
    case AvailabilityReason::suspected_outage: return MeterNotice::suspected_outage;
    default: return MeterNotice::none;
    }
}
}
