#include "energy_schedule.hpp"
#include "clock_policy.hpp"

namespace powerwatch::schedule {
namespace {
bool epoch_ok(std::int64_t epoch) {
    return epoch>=ClockPolicy::earliest && epoch<ClockPolicy::latest;
}
bool known_slot(Slot s) {
    return s==Slot::unknown || s==Slot::scheduled_on ||
           s==Slot::scheduled_off || s==Slot::possible_off;
}
bool fresh(const Schedule& s,Clock now) {
    if (!now.trusted || !s.received.trusted || !epoch_ok(now.epoch) ||
        !epoch_ok(s.received.epoch) || now.monotonic_ms<s.received.monotonic_ms)
        return false;
    const auto age=now.monotonic_ms-s.received.monotonic_ms;
    if (age>refresh_age_ms) return false;
    const auto predicted=s.received.epoch+static_cast<std::int64_t>(age/1000);
    const auto delta=now.epoch-predicted;
    return delta>=-5 && delta<=5 && now.epoch>=s.valid_from &&
           now.epoch<s.valid_until && epoch_ok(s.published) && now.epoch>=s.published &&
           now.epoch-s.published<=max_horizon_s;
}
}
bool valid_scope(Scope s) {
    return s.location && (s.provider==Provider::yasno || s.provider==Provider::dtek);
}
bool normalize(const Feed& f,Scope expected,Clock received,Schedule& out) {
    out={};
    if (!valid_scope(expected) || !(f.scope==expected) || !received.trusted ||
        !epoch_ok(received.epoch) || !epoch_ok(f.published) ||
        !epoch_ok(f.valid_from) || !epoch_ok(f.valid_until) ||
        f.published>received.epoch || received.epoch-f.published>max_horizon_s ||
        f.valid_until<=f.valid_from || f.valid_until-f.valid_from>max_horizon_s ||
        received.epoch>=f.valid_until || f.count>max_intervals ||
        (f.count && !f.intervals)) return false;
    if (f.mode!=Mode::scheduled && f.mode!=Mode::emergency) return false;
    if (f.mode==Mode::emergency && f.count) return false;
    auto previous=f.valid_from;
    for (std::size_t i=0;i<f.count;++i) {
        const auto& v=f.intervals[i];
        if (!known_slot(v.slot) || v.begin<previous ||
            v.end<=v.begin || v.end>f.valid_until) return false;
        previous=v.end;
    }
    out.scope=expected; out.mode=f.mode; out.published=f.published;
    out.valid_from=f.valid_from; out.valid_until=f.valid_until;
    out.received=received; out.count=f.count;
    for (std::size_t i=0;i<f.count;++i) out.intervals[i]=f.intervals[i];
    return true;
}
Projection project(const Schedule& s,Scope expected,Clock now) {
    if (!valid_scope(expected) || !(s.scope==expected) ||
        s.count>max_intervals || !fresh(s,now)) return {};
    if (s.mode==Mode::emergency) return {Mode::emergency,Slot::unknown,0};
    if (s.mode!=Mode::scheduled) return {};
    for (std::size_t i=0;i<s.count;++i) {
        const auto& v=s.intervals[i];
        if (now.epoch>=v.begin && now.epoch<v.end)
            return {Mode::scheduled,v.slot,v.slot==Slot::unknown?0:v.end};
    }
    return {Mode::scheduled,Slot::unknown,0};
}
namespace {
Bucket bucket_kind(Slot slot) {
    switch(slot) {
    case Slot::scheduled_on: return Bucket::planned_on;
    case Slot::scheduled_off: return Bucket::planned_off;
    case Slot::possible_off: return Bucket::possible_off;
    default: return Bucket::unknown;
    }
}
Bucket bucket(const Schedule& s,std::int64_t begin,std::int64_t end) {
    if(begin<s.valid_from || end>s.valid_until) return Bucket::unknown;
    auto cursor=begin;
    auto kind=Bucket::unknown;
    for(std::size_t i=0;i<s.count;++i) {
        const auto& v=s.intervals[i];
        if(v.end<=cursor) continue;
        if(v.begin>cursor || bucket_kind(v.slot)==Bucket::unknown) return Bucket::unknown;
        const auto next=bucket_kind(v.slot);
        kind=kind==Bucket::unknown?next:(kind==next?kind:Bucket::mixed);
        cursor=v.end;
        if(cursor>=end) return kind;
    }
    return Bucket::unknown;
}
}
Timeline project_timeline(const Schedule& s,Scope expected,Clock now) {
    Timeline out{};
    const auto current=project(s,expected,now);
    out.mode=current.mode;
    if(current.mode!=Mode::scheduled) return out;
    out.start=now.epoch;
    for(std::size_t i=0;i<out.slots.size();++i) {
        const auto begin=out.start+static_cast<std::int64_t>(i)*bucket_seconds;
        out.slots[i]=bucket(s,begin,begin+bucket_seconds);
    }
    return out;
}

}
