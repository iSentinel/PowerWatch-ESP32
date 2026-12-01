#include "device_status.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace powerwatch;
using namespace powerwatch::management;
using namespace powerwatch::schedule;
namespace {
constexpr IPv4 ip{192,168,1,10};
constexpr std::uint64_t now=10000;
BoundMeasurement sample() {
    BoundMeasurement m{ip,{}};
    m.snapshot.observation={{{{230.2F,true},{0,true},{231.1F,true}}},now,true};
    m.snapshot.state=MainsState::partial;
    m.snapshot.published_ms=now;
    return m;
}
void measured() {
    auto m=sample();
    auto get=[&](bool network=true) {
        return device_status(ip,m,network,now,{}, {},nullptr,{});
    };
    auto s=get();
    assert(s.supply==Supply::partial && s.voltage[0]==2302 && !s.voltage[1]);
    assert(get(false).voltage[1]==no_voltage);
    m.snapshot.state=MainsState::present;
    assert(get().supply==Supply::pending);
    m.snapshot.observation.phases[0].volts=std::numeric_limits<float>::quiet_NaN();
    assert(get().supply==Supply::unknown && get().voltage[0]==no_voltage);
    m.snapshot.observation.phases[0].volts=401;
    assert(get().voltage[0]==no_voltage);
    m=sample(); m.snapshot.published_ms=now-4001;
    assert(get().voltage[1]==no_voltage);
    m=sample(); m.snapshot.locked=true;
    assert(get().supply==Supply::unknown && get().voltage[0]==no_voltage);
    m=sample(); m.target[3]++;
    assert(get().voltage[0]==no_voltage);
}
void independent() {
    constexpr std::int64_t t=1796083200;
    constexpr Scope scope{Provider::dtek,1};
    ScheduleCache cache(scope);
    const Interval slot{t,t+1800,Slot::scheduled_off};
    assert(cache.replace({scope,Mode::scheduled,t-1,t,t+1800,&slot,1},
        {t,now,true},true)==Update::accepted);
    ServiceSnapshot services{Service::running,Service::waiting,now,true};
    ResourceSnapshot resources{50000,40000,30000,100000,now,true};
    auto s=device_status(ip,sample(),true,now,services,resources,&cache,{t,now,true});
    assert(s.supply==Supply::partial && s.forecast_slot==Slot::scheduled_off);
    assert(s.telegram==Service::running && s.resources.available);
    s=device_status(ip,{},false,now+4001,services,resources,&cache,{t+4,now+4001,true});
    assert(s.supply==Supply::unknown && s.forecast_slot==Slot::scheduled_off);
    assert(s.telegram==Service::unknown && s.resources.available);
    resources.internal_largest=60000;
    s=device_status(ip,{},false,now+4001,services,resources,&cache,{t+4,now,true});
    assert(!s.resources.available && s.forecast_mode==Mode::unknown);
}
}
int main() {
    measured(); independent();
    std::puts("Device status projection: PASS (fresh voltage, zero/null, forecast separation, resource/service bounds)");
}
