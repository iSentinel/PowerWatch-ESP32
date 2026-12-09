#include "hybrid_monitor.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
void availability_reasons() {
    using R=AvailabilityReason;
    constexpr IPv4 ip{192,168,1,10}, router{192,168,1,1};
    HybridConfig c{true,true,true,ip,router,{}};
    BoundMeasurement m{ip,{}};
    PairedPingSnapshot p{ip,router,PingState::unreachable,PingState::reachable,100,false};
    assert(availability_reason(c,m,p,100,true)==R::suspected_outage);
    assert(availability_reason(c,m,p,100,false)==R::network_lost);
    c.direct_mains_verified=false;
    assert(availability_reason(c,m,p,100,true)==R::meter_unreachable);
    assert(availability_reason(c,m,p,3100,true)==R::meter_unreachable);
    assert(availability_reason(c,m,p,3101,true)==R::awaiting_measurement);
    assert(availability_reason(c,m,p,99,true)==R::awaiting_measurement);
    c.direct_mains_verified=true;
    m.snapshot.observation={{{{230,true},{230,true},{230,true}}},100,true};
    m.snapshot.published_ms=100;
    assert(availability_reason(c,m,p,100,true)==R::pending_confirmation);
    m.snapshot.state=MainsState::present;
    assert(availability_reason(c,m,p,100,true)==R::measured_present);
    m.snapshot.observation.phases[0]={0,true};
    m.snapshot.state=MainsState::partial;
    assert(availability_reason(c,m,p,100,true)==R::measured_partial);
    m.snapshot.observation.phases[1]={0,true};
    m.snapshot.observation.phases[2]={0,true};
    m.snapshot.state=MainsState::absent;
    assert(availability_reason(c,m,p,100,true)==R::measured_absent);
    m.snapshot.observation.phases[0].valid=false;
    assert(availability_reason(c,m,p,100,true)==R::invalid_measurement);
    m.snapshot.locked=true;
    assert(availability_reason(c,m,p,100,true)==R::unavailable);
    m.snapshot.locked=false; p.locked=true;
    assert(availability_reason(c,m,p,100,true)==R::unavailable);
    p.locked=false; m.target=router;
    assert(availability_reason(c,m,p,100,true)==R::unavailable);
    m.target=ip; c.enabled=false;
    assert(availability_reason(c,m,p,100,true)==R::unavailable);
}

int main() {
    availability_reasons();
    using H=ShellyHealth;
    constexpr IPv4 ip{192,168,1,10}, router{192,168,1,1};
    HybridConfig c{true,true,true,ip,router,"01234567-89ab-cdef-0123-456789abcdef"};
    BoundMeasurement m{ip,{}};
    PairedPingSnapshot p{ip,router,PingState::unreachable,PingState::reachable,100,false};
    assert(hybrid_health(c,m,p,100,true)==H::suspected_outage);
    auto dispatch=power_check_settings(c,hybrid_health(c,m,p,100,true));
    assert(dispatch.healthchecks && dispatch.health==HealthSignal::unhealthy);
    Endpoint endpoint{};
    assert(healthchecks_endpoint(endpoint,dispatch.healthchecks,dispatch.uuid,dispatch.health));
    assert(std::string_view(endpoint.data())=="https://hc-ping.com/01234567-89ab-cdef-0123-456789abcdef/fail");
    assert(std::string_view(endpoint.data()).find("/fail")!=std::string_view::npos);
    assert(!dispatch.svitlobot && !dispatch.custom);
    assert(hybrid_health(c,m,p,3101,true)==H::unknown);
    assert(hybrid_health(c,m,p,100,false)==H::unknown);
    auto wrong=p; wrong.meter=router;
    assert(hybrid_health(c,m,wrong,100,true)==H::unknown);
    auto wrong_rpc=m; wrong_rpc.target=router;
    assert(hybrid_health(c,wrong_rpc,p,100,true)==H::unknown);
    c.direct_mains_verified=false;
    assert(hybrid_health(c,m,p,100,true)==H::unknown);
    c.direct_mains_verified=true;
    m.snapshot.observation={{{{230,true},{230,true},{230,true}}},100,true};
    m.snapshot.published_ms=100;
    assert(hybrid_health(c,m,p,100,true)==H::unknown);
    m.snapshot.state=MainsState::present;
    assert(hybrid_health(c,m,p,100,true)==H::measured_present);
    assert(power_check_settings(c,H::measured_present).health==HealthSignal::healthy);
    m.snapshot.observation.phases[0]={0,true};
    assert(hybrid_health(c,m,p,100,true)==H::unknown);
    m.snapshot.state=MainsState::partial;
    assert(hybrid_health(c,m,p,100,true)==H::measured_partial);
    m.snapshot.observation.phases[1].valid=false;
    assert(hybrid_health(c,m,p,100,true)==H::unknown);
    m.snapshot.locked=true;
    assert(hybrid_health(c,m,p,100,true)==H::unknown);
    assert(!power_check_settings(c,H::unknown).healthchecks);
    c.enabled=false;
    assert(!power_check_settings(c,H::suspected_outage).healthchecks);
    c.enabled=true; c.power_check_uuid="invalid";
    assert(!power_check_settings(c,H::suspected_outage).healthchecks);
    std::puts("Hybrid monitor: PASS (bound targets, fresh evidence, dedicated check)");
}
