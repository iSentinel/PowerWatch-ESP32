#include "hybrid_display.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace powerwatch;
int main() {
    constexpr IPv4 ip{192,168,1,10}, router{192,168,1,1};
    HybridConfig c{true,true,true,ip,router,"01234567-89ab-cdef-0123-456789abcdef"};
    BoundMeasurement m{ip,{}};
    PairedPingSnapshot p{ip,router,PingState::unreachable,PingState::reachable,100,false};
    auto model=hybrid_display_model(c,m,p,100,true);
    assert(model.status==MonitorStatus::suspected_outage);
    for (const auto& v:model.voltage) assert(std::string_view(v.data())=="--.- V");
    assert(hybrid_display_model(c,m,p,3101,true).status==MonitorStatus::unknown);
    assert(hybrid_display_model(c,m,p,100,false).status==MonitorStatus::unknown);
    p.meter_state=PingState::unknown;
    assert(hybrid_display_model(c,m,p,100,true).status==MonitorStatus::unknown);
    m.snapshot.observation={{{{0,true},{0,true},{0,true}}},100,true};
    m.snapshot.published_ms=100;
    assert(hybrid_display_model(c,m,p,100,true).status==MonitorStatus::pending);
    m.snapshot.state=MainsState::absent;
    model=hybrid_display_model(c,m,p,100,true);
    assert(model.status==MonitorStatus::absent);
    for (const auto& v:model.voltage) assert(std::string_view(v.data())=="0.0 V");
    p.reference=ip;
    model=hybrid_display_model(c,m,p,100,true);
    assert(model.status==MonitorStatus::unknown);
    for (const auto& v:model.voltage) assert(std::string_view(v.data())=="--.- V");
    p.reference=router;
    m.snapshot.observation.phases={{{230,true},{230,true},{230,true}}};
    assert(hybrid_display_model(c,m,p,100,true).status==MonitorStatus::pending);
    m.snapshot.state=MainsState::present;
    assert(hybrid_display_model(c,m,p,100,true).status==MonitorStatus::present);
    // Each phase is marked with the limits from the settings.
    using L=VoltageLevel;
    m.snapshot.observation.phases={{{200,true},{230,true},{260,true}}};
    model=hybrid_display_model(c,m,p,100,true);
    assert(model.level[0]==L::low && model.level[1]==L::normal && model.level[2]==L::high);
    c.limits={30,190,220};
    model=hybrid_display_model(c,m,p,100,true);
    assert(model.level[0]==L::normal && model.level[1]==L::high);
    assert(hybrid_display_model(c,m,p,60000,true).level[0]==L::invalid);
    // The same raw sample remains in the worker snapshot between polls.
    VoltagePublication publication{};
    assert(publication.update(m.snapshot.observation, model));
    assert(publication.available[0]);
    auto expired = hybrid_display_model(c, m, p, 4101, true);
    assert(publication.update(m.snapshot.observation, expired));
    assert(!publication.available[0]);
    assert(!publication.update(m.snapshot.observation, expired));
    m.snapshot.observation.observed_ms = 4200;
    m.snapshot.published_ms = 4200;
    assert(publication.update(m.snapshot.observation, hybrid_display_model(c, m, p, 4200, true)));
    assert(publication.available[0]);
    assert(publication.update(m.snapshot.observation, hybrid_display_model(c, m, p, 4200, false)));
    assert(!publication.available[0]);
    c.enabled=false;
    assert(hybrid_display_model(c,m,p,100,true).status==MonitorStatus::unknown);
    std::puts("Hybrid display: PASS (inferred/confirmed separation, stale, pending, identity)");
}
