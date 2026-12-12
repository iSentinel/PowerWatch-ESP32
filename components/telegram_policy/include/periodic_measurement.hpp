#pragma once
#include "periodic_cadence.hpp"
#include "voltage_text.hpp"

namespace powerwatch {

// Explicit decivolt thresholds. No implicit device configuration change.
struct CadenceThresholds {
    std::uint16_t critical_low,warning_low,warning_high,critical_high;
};

constexpr bool valid_cadence_thresholds(const CadenceThresholds& t) {
    return t.critical_low>0 && t.critical_low<t.warning_low &&
           t.warning_low<t.warning_high && t.warning_high<t.critical_high &&
           t.critical_high<=4000;
}

constexpr PeriodicQuality cadence_quality(std::uint16_t v,
                                           const CadenceThresholds& t) {
    using Q=PeriodicQuality;
    if (!valid_cadence_thresholds(t) || v>4000) return Q::unknown;
    if (v<=t.critical_low) return Q::critical_low;
    if (v>=t.critical_high) return Q::critical_high;
    if (v<=t.warning_low) return Q::warning_low;
    if (v>=t.warning_high) return Q::warning_high;
    return Q::normal;
}

struct CadenceMeasurement {
    CadenceSnapshot phases{};
    IPv4 meter{};
    CadenceThresholds limits{};
    std::uint64_t observed_ms=0,event_sequence=0;
    bool valid=false;
};

// Use exactly the existing text delivery projection admission rules.
// Partial/absent/unknown supply stays outside periodic voltage advice;
// event/recovery handling belongs to the durable delivery owner.
inline CadenceMeasurement cadence_measurement(const IPv4& meter,
    BoundMeasurement sample,std::uint64_t now,bool admitted,
    const CadenceThresholds& limits) {
    CadenceMeasurement result{};
    if (!valid_cadence_thresholds(limits) ||
        sample.snapshot.published_ms<sample.snapshot.observation.observed_ms)
        return result;
    const auto projection=voltage_projection(meter,sample,now,admitted);
    if (!projection.context.admitted || !projection.size) return result;
    for (std::size_t i=0;i<result.phases.size();++i) {
        const auto v=static_cast<std::uint16_t>(
            std::lround(sample.snapshot.observation.phases[i].volts*10));
        result.phases[i]={v,cadence_quality(v,limits),true};
    }
    result.meter=meter;
    result.limits=limits;
    result.observed_ms=sample.snapshot.observation.observed_ms;
    result.event_sequence=projection.context.event_sequence;
    result.valid=true;
    return result;
}

// A changed measurement scope or event must be handled separately.
// This predicate neither verifies a delivery receipt nor admits a send.
inline bool comparable_cadence_measurements(
    const CadenceMeasurement& previous,const CadenceMeasurement& current) {
    const auto& a=previous.limits;
    const auto& b=current.limits;
    return previous.valid && current.valid &&
        valid_cadence_thresholds(a) && valid_cadence_thresholds(b) &&
        previous.meter==current.meter &&
        a.critical_low==b.critical_low && a.warning_low==b.warning_low &&
        a.warning_high==b.warning_high && a.critical_high==b.critical_high &&
        previous.event_sequence!=0 &&
        previous.event_sequence==current.event_sequence &&
        previous.observed_ms<=current.observed_ms;
}

}
