#include "history_measurement.hpp"
#include <cmath>

namespace powerwatch::graphics {
bool history_point(const BoundMeasurement& input,const IPv4& meter,
                   std::uint64_t boot,std::uint64_t now_ms,bool admitted,
                   HistoryPoint& out) {
    out={};
    const auto& s=input.snapshot;
    const auto& o=s.observation;
    if (!admitted || !boot || !private_target(meter) || input.target!=meter ||
        s.locked || !s.published_ms || s.published_ms>now_ms ||
        now_ms-s.published_ms>4000) return false;
    HistoryPoint result{meter,boot,s.published_ms,{},false};
    if (o.received) {
        if (o.observed_ms>s.published_ms ||
            now_ms-o.observed_ms>OutagePolicy::freshness_ms) return false;
        for (const auto& phase:o.phases)
            if (phase.valid && (!std::isfinite(phase.volts) ||
                               phase.volts<0 || phase.volts>400)) return false;
        result.at_ms=o.observed_ms;
        result.phases=o.phases;
        result.received=true;
    } else {
        for (const auto& phase:o.phases)
            if (phase.valid) return false;
    }
    out=result;
    return true;
}
}
