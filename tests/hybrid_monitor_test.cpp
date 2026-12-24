#include "hybrid_monitor.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
int main() {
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
    c.reference_independent=false;
    assert(hybrid_health(c,m,p,100,true)==H::unknown);
    c.reference_independent=true;
    // Nothing is confirmed until the owner sets both flags.
    assert(!installation_confirmed(HybridConfig{}));
    assert(!installation_confirmed({true,true,false,ip,router,{}}));
    assert(!installation_confirmed({true,false,true,ip,router,{}}));
    assert(installation_confirmed({true,true,true,ip,router,{}}));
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
