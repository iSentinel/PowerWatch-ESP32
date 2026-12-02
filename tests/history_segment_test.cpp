#include "history_segment.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
using Action=SegmentAction;
MinuteRecord record(std::uint64_t minute) {
    MinuteRecord r{};
    r.meter=meter; r.boot=7;
    r.minute.start_ms=minute*minute_ms;
    r.minute.points=1; r.minute.missing=1;
    return r;
}
void day_boundary() {
    auto first=record(0);
    auto plan=plan_history_segment(meter,7,first,nullptr,0);
    assert(plan.action==Action::create && plan.index==0);
    for (unsigned i=1;i<segment_minutes;++i) {
        auto next=record(i);
        plan=plan_history_segment(meter,7,next,&first,i);
        assert(plan.action==Action::append && plan.index==0);
        first=next;
    }
    plan=plan_history_segment(meter,7,record(segment_minutes),&first,segment_minutes);
    assert(plan.action==Action::rotate && plan.index==1);
    plan=plan_history_segment(meter,7,record(5*segment_minutes),&first,segment_minutes);
    assert(plan.action==Action::rotate && plan.index==5);
    assert(segment_max_bytes==103680);
}
void invalid() {
    auto prior=record(1);
    auto next=record(2);
    assert(plan_history_segment(meter,7,next,nullptr,1).action==Action::reject);
    assert(plan_history_segment(meter,7,next,&prior,0).action==Action::reject);
    assert(plan_history_segment(meter,7,next,&prior,3).action==Action::reject);
    assert(plan_history_segment(meter,7,next,&prior,1441).action==Action::reject);
    assert(plan_history_segment(meter,7,prior,&prior,1).action==Action::reject);
    assert(plan_history_segment(meter,7,record(0),&prior,1).action==Action::reject);
    assert(plan_history_segment(meter,8,next,&prior,1).action==Action::reject);
    prior.boot=8;
    assert(plan_history_segment(meter,7,next,&prior,1).action==Action::reject);
    next.minute.points=0;
    assert(plan_history_segment(meter,7,next,nullptr,0).action==Action::reject);
}
void extreme() {
    const auto max=std::numeric_limits<std::uint64_t>::max()/minute_ms;
    auto prior=record(max-1);
    auto next=record(max);
    const auto plan=plan_history_segment(meter,7,next,&prior,1);
    assert(plan.action==Action::append || plan.action==Action::rotate);
    assert(plan.index==next.minute.start_ms/segment_duration_ms);
}
}
int main() {
    day_boundary(); invalid(); extreme();
    std::puts("History segment policy: PASS (1440 minute boundary, skipped days, scope, overflow)");
}
