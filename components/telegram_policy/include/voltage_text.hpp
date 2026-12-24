#pragma once
#include "bound_measurement.hpp"
#include "message_policy.hpp"
#include "voltage_level.hpp"
#include <cmath>
#include <cstdio>
#include <string_view>

namespace powerwatch {
// Short Ukrainian note after a phase value outside the normal band.
inline const char* voltage_note(float volts, const VoltageLimits& limits = {}) {
    switch (voltage_level(volts, true, limits)) {
    case VoltageLevel::low: return " (низька)";
    case VoltageLevel::high: return " (висока)";
    default: return "";
    }
}

struct VoltageProjection {
    MessageContext context{};
    std::array<char,672> text{};  // state, voltages and the outage schedule
    std::size_t size=0;
    bool silent=false;  // a new message makes no sound, see QuietHours
    std::string_view view() const { return {text.data(),size}; }
};

// Only current, bound measured evidence is eligible for a voltage post.
// The latest event is metadata; it is not a durable event queue.
inline VoltageProjection voltage_projection(const IPv4& configured,
    BoundMeasurement bound,std::uint64_t now,bool admitted) {
    VoltageProjection out{};
    if (!admitted || !private_target(configured) || bound.target!=configured ||
        bound.snapshot.locked) return out;
    const auto s=fresh_measurement(bound.snapshot,now,true);
    if (!s.observation.received) return out;
    for (const auto& phase:s.observation.phases)
        if (!phase.valid || !std::isfinite(phase.volts) ||
            phase.volts<0 || phase.volts>400) return out;
    const auto measured=classify(s.observation,now,OutagePolicy::freshness_ms,
                                 VoltageLimits{}.absent);
    if (measured==MainsState::unknown || measured!=s.state ||
        !s.last_event.sequence || s.last_event.event.observed_ms>now ||
        s.last_event.event.current!=measured) return out;
    out.context.admitted=true;
    out.context.observation_fresh=true;
    out.context.current=measured;
    out.context.event_sequence=s.last_event.sequence;
    out.context.event=s.last_event.event;
    if (measured!=MainsState::present) return out;
    std::array<unsigned,3> tenth{};
    for (unsigned i=0;i<3;++i)
        tenth[i]=static_cast<unsigned>(std::lround(s.observation.phases[i].volts*10));
    const auto& p=s.observation.phases;
    const int n=std::snprintf(out.text.data(),out.text.size(),
        "Є світло\nНапруга\nL1: %u.%u В%s\nL2: %u.%u В%s\nL3: %u.%u В%s",
        tenth[0]/10,tenth[0]%10,voltage_note(p[0].volts),
        tenth[1]/10,tenth[1]%10,voltage_note(p[1].volts),
        tenth[2]/10,tenth[2]%10,voltage_note(p[2].volts));
    if (n<0 || static_cast<std::size_t>(n)>=out.text.size()) return {};
    out.size=static_cast<std::size_t>(n);
    return out;
}
}
