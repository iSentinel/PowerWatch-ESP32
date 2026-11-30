#include "hybrid_supervisor.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace powerwatch;
struct Driver {
    TransportMailbox box;
    unsigned submitted=0;
    bool submit(const Dispatch& d,bool network,bool time) {
        assert(network && time);
        ++submitted;
        return box.submit(d);
    }
    bool cancel(std::uint64_t token) { return box.cancel(token); }
    bool poll(Completion& r) { return box.poll(r); }
};

int main() {
    using H=ShellyHealth;
    HybridProfile p{};
    p.enabled=p.direct_mains=p.independent_reference=true;
    p.meter={192,168,1,10}; p.reference={192,168,1,1};
    std::memcpy(p.uuid.data(),"01234567-89ab-cdef-0123-456789abcdef",36);
    HybridSupervisor s;
    Driver d;
    BoundMeasurement meter{p.meter,{}};
    PairedPingSnapshot pair{p.meter,p.reference,PingState::unreachable,
                            PingState::reachable,60000,false};
    assert(s.step(d,meter,pair,60000,true,true)==H::unknown);
    assert(!s.configure(p,false,0));
    assert(s.configure(p,true,0));
    assert(!s.configure(p,true,0));
    assert(s.step(d,meter,pair,60000,true,false)==H::suspected_outage);
    assert(d.submitted==0);
    assert(s.step(d,meter,pair,60000,true,true)==H::suspected_outage);
    Dispatch request{};
    assert(d.box.take(request) && s.busy());
    assert(std::string_view(request.endpoint.data()).find("/fail")!=std::string_view::npos);
    pair.meter_state=PingState::unknown;
    assert(s.step(d,meter,pair,60001,true,true)==H::unknown);
    assert(d.box.cancellation().load());
    assert(d.box.complete(request.request.token,{false,true}));
    s.step(d,meter,pair,60002,true,true);
    assert(!s.busy() && !s.locked());
    meter.snapshot.observation={{{{230,true},{230,true},{230,true}}},120000,true};
    meter.snapshot.state=MainsState::present;
    meter.snapshot.published_ms=120000;
    pair.observed_ms=120000;
    assert(s.step(d,meter,pair,120000,true,true)==H::measured_present);
    assert(d.submitted==2 && d.box.take(request));
    assert(std::string_view(request.endpoint.data())==
           "https://hc-ping.com/01234567-89ab-cdef-0123-456789abcdef");
    s.step(d,meter,pair,119999,true,true);
    assert(s.locked() && d.box.cancellation().load());
    assert(d.box.complete(request.request.token,{false,true}));
    s.step(d,meter,pair,120001,true,true);
    assert(!s.busy() && s.locked());
    s.step(d,meter,pair,200000,true,true);
    assert(d.submitted==2);
    std::puts("Hybrid supervisor: PASS (closed gates, fail, cancel, recovery, rollback)");
}
