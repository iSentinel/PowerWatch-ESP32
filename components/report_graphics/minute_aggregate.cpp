#include "minute_aggregate.hpp"
#include <algorithm>
#include <cmath>

namespace powerwatch::graphics {
namespace {
bool convert(const HistoryPoint& point,VoltageSample& values) {
    values.fill(missing_voltage);
    for (unsigned i=0;i<3;++i) {
        const auto phase=point.phases[i];
        if (!phase.valid) continue;
        if (!point.received || !std::isfinite(phase.volts) ||
            phase.volts<0 || phase.volts>400) return false;
        values[i]=static_cast<std::uint16_t>(std::lround(phase.volts*10));
    }
    return true;
}
void record(MinuteAggregate& bucket,const HistoryPoint& point,
            const VoltageSample& values) {
    ++bucket.points;
    if (!point.received) ++bucket.missing;
    for (unsigned i=0;i<3;++i) {
        const auto v=values[i];
        if (v==missing_voltage) continue;
        auto& phase=bucket.phases[i];
        phase.minimum=phase.count?std::min(phase.minimum,v):v;
        phase.maximum=phase.count?std::max(phase.maximum,v):v;
        phase.sum+=v;
        ++phase.count;
    }
}
}
AggregateResult MinuteAggregator::append(const HistoryPoint& point,MinuteAggregate& closed) {
    closed={};
    VoltageSample values{};
    if (!boot_ || !private_target(meter_) || point.meter!=meter_ ||
        point.boot!=boot_ || (seen_ && (point.at_ms<=last_ || point.at_ms-last_<1000)) ||
        !convert(point,values)) return AggregateResult::rejected;
    const auto start=point.at_ms-point.at_ms%minute_ms;
    const bool rollover=seen_ && start!=active_.start_ms;
    if (rollover) {
        closed=active_;
        active_={};
    }
    if (!seen_ || rollover) active_.start_ms=start;
    record(active_,point,values);
    seen_=true;
    last_=point.at_ms;
    return rollover?AggregateResult::closed:AggregateResult::accepted;
}
bool MinuteAggregator::current(MinuteAggregate& out) const {
    out={};
    if (!seen_) return false;
    out=active_;
    return true;
}
}
