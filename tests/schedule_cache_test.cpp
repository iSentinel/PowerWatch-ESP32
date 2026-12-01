#include "schedule_cache.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
namespace {
constexpr std::int64_t t=1796083200;
constexpr Scope scope{Provider::yasno,5};
constexpr Interval on[]{{t,t+1800,Slot::scheduled_on}};
constexpr Interval off[]{{t,t+1800,Slot::scheduled_off}};
Clock at(unsigned n) { return {t+n,1000+n*1000ULL,true}; }
Feed feed(std::int64_t revision,const Interval* v=on) {
    return {scope,Mode::scheduled,revision,t,t+1800,v,1};
}
void revision_policy() {
    ScheduleCache cache(scope);
    assert(cache.replace(feed(t-20),at(0),true)==Update::accepted);
    assert(cache.view(at(1)).slot==Slot::scheduled_on);
    assert(cache.replace(feed(t-21,off),at(2),true)==Update::stale);
    assert(cache.view(at(3)).mode==Mode::unknown);
    assert(cache.replace(feed(t-20),at(4),true)==Update::accepted);
    assert(cache.replace(feed(t-20,off),at(5),true)==Update::conflict);
    assert(cache.view(at(6)).mode==Mode::unknown);
    assert(cache.replace(feed(t-20),at(7),true)==Update::conflict);
    assert(cache.replace(feed(t-19,off),at(8),true)==Update::accepted);
    assert(cache.view(at(9)).slot==Slot::scheduled_off);
    auto emergency=feed(t-18); emergency.mode=Mode::emergency;
    emergency.count=0; emergency.intervals=nullptr;
    assert(cache.replace(emergency,at(10),true)==Update::accepted);
    assert(cache.view(at(11)).mode==Mode::emergency);
    assert(cache.replace(feed(t-19),at(12),true)==Update::stale);
    assert(cache.view(at(13)).mode==Mode::unknown);
}
void expiry_policy() {
    ScheduleCache cache(scope);
    assert(cache.replace(feed(t-20),at(0),false)==Update::rejected);
    assert(cache.view(at(0)).mode==Mode::unknown);
    assert(cache.replace(feed(t-20),at(0),true)==Update::accepted);
    assert(cache.view(at(900)).slot==Slot::scheduled_on);
    assert(cache.view(at(901)).mode==Mode::unknown);
    assert(cache.replace(feed(t-20),at(902),true)==Update::accepted);
    auto jumped=at(903); jumped.epoch+=100;
    assert(cache.view(jumped).mode==Mode::unknown);
    assert(cache.view(at(904)).mode==Mode::unknown);
    assert(cache.replace(feed(t-20),at(905),true)==Update::accepted);
    auto wrong=feed(t-19); wrong.scope.location=6;
    assert(cache.replace(wrong,at(906),true)==Update::rejected);
    assert(cache.view(at(907)).mode==Mode::unknown);
    assert(cache.replace(feed(t-20),at(908),true)==Update::accepted);
    cache.invalidate();
    assert(cache.view(at(909)).mode==Mode::unknown);
    assert(cache.replace(feed(t-19),at(910),true)==Update::accepted);
    assert(cache.view(at(909)).mode==Mode::unknown && cache.locked());
    assert(cache.replace(feed(t-18),at(911),true)==Update::locked);
}
}
int main() {
    revision_policy(); expiry_policy();
    std::puts("Schedule cache: PASS (revision rollback, conflicts, refresh, clock latch, emergency)");
}
