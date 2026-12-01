#include "schedule_cache.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
namespace {
constexpr std::int64_t t=1796083200;
constexpr Scope scope{Provider::dtek,9};
void buckets() {
    const Interval intervals[]{{t,t+900,Slot::scheduled_on},
        {t+900,t+1800,Slot::scheduled_on},
        {t+1800,t+2700,Slot::scheduled_off},
        {t+2700,t+3600,Slot::possible_off},
        {t+3600,t+4500,Slot::scheduled_off},
        {t+5400,t+7200,Slot::possible_off},
        {t+7200,t+9000,Slot::unknown},
        {t+9000,t+10800,Slot::scheduled_off}};
    const Feed f{scope,Mode::scheduled,t-1,t,t+10801,intervals,8};
    ScheduleCache cache(scope);
    assert(cache.replace(f,{t,1000,true},true)==Update::accepted);
    auto view=cache.timeline({t,1000,true});
    assert(view.mode==Mode::scheduled && view.start==t);
    const std::array<Bucket,6> expected{Bucket::planned_on,Bucket::mixed,
        Bucket::unknown,Bucket::possible_off,Bucket::unknown,Bucket::planned_off};
    for(std::size_t i=0;i<view.slots.size();++i)
        assert(view.slots[i]==(i<expected.size()?expected[i]:Bucket::unknown));
    view=cache.timeline({t+60,61000,true});
    assert(view.start==t+60 && view.slots[0]==Bucket::mixed);
    view=cache.timeline({t+901,902000,true});
    assert(view.mode==Mode::unknown && !view.start);
    for(auto value:view.slots) assert(value==Bucket::unknown);
}
void age_and_emergency() {
    const Interval on{t,t+86400,Slot::scheduled_on};
    Feed f{scope,Mode::scheduled,t-max_horizon_s,t,t+86400,&on,1};
    ScheduleCache cache(scope);
    assert(cache.replace(f,{t,0,true},true)==Update::accepted);
    assert(cache.timeline({t,0,true}).slots[47]==Bucket::planned_on);
    assert(cache.timeline({t+1,1000,true}).mode==Mode::unknown);
    f.mode=Mode::emergency; f.published=t; f.count=0; f.intervals=nullptr;
    assert(cache.replace(f,{t+2,2000,true},true)==Update::accepted);
    const auto emergency=cache.timeline({t+3,3000,true});
    assert(emergency.mode==Mode::emergency && !emergency.start);
    for(auto value:emergency.slots) assert(value==Bucket::unknown);
    auto invalid=cache.timeline({t+3,3000,false});
    assert(invalid.mode==Mode::unknown);
    assert(cache.timeline({t+4,4000,true}).mode==Mode::unknown);
}
}
int main() {
    buckets(); age_and_emergency();
    std::puts("Schedule timeline: PASS (full coverage, mixed, gaps, rolling, expiry, emergency)");
}
