#include "device_status.hpp"
#include <cmath>

namespace powerwatch::management {
namespace {
bool fresh(std::uint64_t now,std::uint64_t sampled,std::uint64_t ttl) {
    return now>=sampled && now-sampled<=ttl;
}
Service valid_service(Service s) {
    switch(s) {
    case Service::disabled: case Service::waiting: case Service::running:
    case Service::locked: case Service::stopped: return s;
    default:return Service::unknown;
    }
}
void measurement(DeviceStatus& out,const IPv4& expected,const BoundMeasurement& meter) {
    if(!private_target(expected) || meter.target!=expected) return;
    auto snap=fresh_measurement(meter.snapshot,out.uptime_ms,out.network);
    if(!snap.observation.received) return;
    for(unsigned i=0;i<3;++i) {
        auto& p=snap.observation.phases[i];
        if(!p.valid || !std::isfinite(p.volts) || p.volts<0 || p.volts>400) {
            p.valid=false; continue;
        }
        out.voltage[i]=static_cast<std::uint16_t>(std::lround(p.volts*10));
    }
    const auto observed=classify(snap.observation,out.uptime_ms,15000,30);
    if(observed==MainsState::unknown) return;
    if(observed!=snap.state) { out.supply=Supply::pending; return; }
    switch(observed) {
    case MainsState::present:out.supply=Supply::present;break;
    case MainsState::partial:out.supply=Supply::partial;break;
    case MainsState::absent:out.supply=Supply::absent;break;
    default:break;
    }
}
}
DeviceStatus device_status(const IPv4& expected,const BoundMeasurement& meter,
    bool network,std::uint64_t now,ServiceSnapshot services,ResourceSnapshot resources,
    schedule::ScheduleCache* cache,schedule::Clock clock) {
    DeviceStatus out{};
    out.uptime_ms=now; out.network=network;
    measurement(out,expected,meter);
    if(services.available && fresh(now,services.published_ms,4000)) {
        out.telegram=valid_service(services.telegram);
        out.healthchecks=valid_service(services.healthchecks);
    }
    if(resources.available && fresh(now,resources.published_ms,60000) &&
       resources.internal_min<=resources.internal_free &&
       resources.internal_largest<=resources.internal_free) out.resources=resources;
    if(cache && clock.monotonic_ms==now) {
        const auto forecast=cache->view(clock);
        out.forecast_mode=forecast.mode; out.forecast_slot=forecast.slot;
        out.forecast_interval_end=forecast.interval_end;
    }
    return out;
}
}
