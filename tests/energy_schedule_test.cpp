#include "energy_schedule.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
namespace {
constexpr std::int64_t t=1796083200;
constexpr Scope scope{Provider::dtek,1};
constexpr Clock receipt{t,1000,true};
constexpr Interval slots[]{{t,t+180,Slot::scheduled_on},
    {t+180,t+360,Slot::scheduled_off},{t+420,t+600,Slot::possible_off}};
Feed fixture() { return {scope,Mode::scheduled,t-60,t,t+1800,slots,3}; }
Clock at(unsigned seconds) { return {t+seconds,1000+seconds*1000ULL,true}; }
void normal() {
    Schedule model{};
    assert(normalize(fixture(),scope,receipt,model));
    assert(project(model,scope,at(0)).slot==Slot::scheduled_on);
    assert(project(model,scope,at(179)).interval_end==t+180);
    assert(project(model,scope,at(180)).slot==Slot::scheduled_off);
    assert(project(model,scope,at(360)).slot==Slot::unknown);
    assert(project(model,scope,at(420)).slot==Slot::possible_off);
    assert(project(model,scope,at(600)).slot==Slot::unknown);
    assert(project(model,scope,at(900)).mode==Mode::scheduled);
    assert(project(model,scope,at(901)).mode==Mode::unknown);
    assert(project(model,{Provider::yasno,1},at(1)).mode==Mode::unknown);
    assert(project(model,{Provider::dtek,2},at(1)).mode==Mode::unknown);
    auto now=at(1); now.trusted=false;
    assert(project(model,scope,now).mode==Mode::unknown);
    now=receipt; --now.monotonic_ms;
    assert(project(model,scope,now).mode==Mode::unknown);
    now=at(1); now.epoch+=6;
    assert(project(model,scope,now).mode==Mode::unknown);
}
void invalid() {
    Schedule model{};
    for(unsigned fault=0;fault<10;++fault) {
        auto feed=fixture();
        auto clock=receipt;
        if(fault==0) feed.scope.location=2;
        if(fault==1) feed.published=t+1;
        if(fault==2) feed.published=t-max_horizon_s-1;
        if(fault==3) feed.valid_until=t;
        if(fault==4) feed.valid_until=t+max_horizon_s+1;
        if(fault==5) feed.count=max_intervals+1;
        if(fault==6) feed.intervals=nullptr;
        if(fault==7) feed.mode=Mode::unknown;
        if(fault==8) clock.trusted=false;
        if(fault==9) feed.mode=Mode::emergency;
        assert(normalize(fixture(),scope,receipt,model));
        assert(!normalize(feed,scope,clock,model) && model.mode==Mode::unknown);
    }
    Interval bad[]{{t,t+180,Slot::scheduled_on},{t+179,t+360,Slot::scheduled_off}};
    auto feed=fixture(); feed.intervals=bad; feed.count=2;
    assert(!normalize(feed,scope,receipt,model));
    bad[1].begin=t+180; bad[1].end=t+180;
    assert(!normalize(feed,scope,receipt,model));
    bad[1].end=t+360; bad[1].slot=static_cast<Slot>(255);
    assert(!normalize(feed,scope,receipt,model));
}
void emergency() {
    Schedule model{};
    auto feed=fixture(); feed.mode=Mode::emergency; feed.count=0;
    feed.intervals=nullptr;
    assert(normalize(feed,scope,receipt,model));
    const auto view=project(model,scope,at(1));
    assert(view.mode==Mode::emergency && view.slot==Slot::unknown && !view.interval_end);
    assert(project(model,scope,at(901)).mode==Mode::unknown);
    feed.mode=Mode::scheduled; feed.valid_from=t+60;
    assert(normalize(feed,scope,receipt,model));
    assert(project(model,scope,at(59)).mode==Mode::unknown);
    assert(project(model,scope,at(60)).mode==Mode::scheduled);
}
}
int main() {
    normal(); invalid(); emergency();
    std::puts("Energy schedule: PASS (scope, UTC intervals, gaps, expiry, clock, emergency)");
}
