#pragma once
#include "bound_measurement.hpp"
#include "message_policy.hpp"
#include <cmath>
#include <cstdio>
#include <string_view>

namespace powerwatch {
struct VoltageProjection {
    MessageContext context{};
    std::array<char,160> text{};
    std::size_t size=0;
    std::string_view view() const { return {text.data(),size}; }
};

enum class MeterNotice { none, unreachable, suspected_outage };

// The caller must derive the notice from qualified, fresh paired evidence.
// Never invent voltage or a measured supply event for a diagnostic edit.
inline VoltageProjection meter_notice_projection(MeterNotice notice) {
    VoltageProjection out{};
    std::string_view text;
    switch (notice) {
    case MeterNotice::unreachable:
        text="Лічильник недоступний\nДостовірних даних про напругу немає";
        break;
    case MeterNotice::suspected_outage:
        text="Ймовірно, світла немає\nЛічильник недоступний";
        break;
    default: return out;
    }
    if (text.size()>=out.text.size()) return out;
    for (std::size_t i=0;i<text.size();++i) out.text[i]=text[i];
    out.size=text.size();
    return out;
}

// Only current, bound measured evidence is eligible for a voltage post.
// The latest event is metadata; it is not a durable event queue.
inline VoltageProjection voltage_projection(const IPv4& configured,
    BoundMeasurement bound,std::uint64_t now,bool admitted,
    bool publish_nonpresent=false) {
    VoltageProjection out{};
    if (!admitted || !private_target(configured) || bound.target!=configured ||
        bound.snapshot.locked) return out;
    const auto s=fresh_measurement(bound.snapshot,now,true);
    if (!s.observation.received) return out;
    const auto measured=classify(s.observation,now,OutagePolicy::freshness_ms,30.0F);
    if (measured==MainsState::unknown || measured!=s.state ||
        !s.last_event.sequence || s.last_event.event.observed_ms>now ||
        s.last_event.event.current!=measured) return out;
    out.context.admitted=true;
    out.context.observation_fresh=true;
    out.context.current=measured;
    out.context.event_sequence=s.last_event.sequence;
    out.context.event=s.last_event.event;
    out.context.publish_nonpresent=publish_nonpresent;
    if (measured!=MainsState::present && !publish_nonpresent) return out;
    const char* title=measured==MainsState::present?"Є світло":
        measured==MainsState::partial?"Частково немає світла":"Світла немає";
    std::array<unsigned,3> tenth{};
    for (unsigned i=0;i<3;++i)
        tenth[i]=static_cast<unsigned>(std::lround(s.observation.phases[i].volts*10));
    const int n=std::snprintf(out.text.data(),out.text.size(),
        "%s\nНапруга\nL1: %u.%u В\nL2: %u.%u В\nL3: %u.%u В",
        title,
        tenth[0]/10,tenth[0]%10,tenth[1]/10,tenth[1]%10,tenth[2]/10,tenth[2]%10);
    if (n<0 || static_cast<std::size_t>(n)>=out.text.size()) return {};
    out.size=static_cast<std::size_t>(n);
    return out;
}
}
