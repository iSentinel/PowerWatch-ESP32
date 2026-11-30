#include "power_check_runtime.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace powerwatch;
struct Driver {
    TransportMailbox box;
    unsigned starts=0, submits=0;
    bool available=true;
    bool start() { ++starts; return available; }
    bool submit(const Dispatch& d,bool network,bool time) {
        assert(network && time);
        ++submits;
        return box.submit(d);
    }
    bool cancel(std::uint64_t token) { return box.cancel(token); }
    bool poll(Completion& result) { return box.poll(result); }
};
HybridProfile profile() {
    HybridProfile p{};
    p.enabled=p.direct_mains=p.independent_reference=true;
    p.meter={192,168,1,10}; p.reference={192,168,1,1};
    std::memcpy(p.uuid.data(),"01234567-89ab-cdef-0123-456789abcdef",36);
    return p;
}
void test_gates() {
    const auto p=profile();
    BoundMeasurement m{p.meter,{}};
    PairedPingSnapshot pair{p.meter,p.reference,PingState::unreachable,
                            PingState::reachable,60000,false};
    PowerCheckRuntime runtime;
    Driver driver;
    runtime.step(driver,m,pair,0,{true,true,true,true});
    assert(!driver.starts && !driver.submits);
    assert(!runtime.configure(p,false,0));
    assert(runtime.configure(p,true,0));
    assert(!runtime.configure(p,true,0));
    for (auto gate : {PowerCheckAdmission{false,true,true,true},
                     PowerCheckAdmission{true,false,true,true},
                     PowerCheckAdmission{true,true,false,true},
                     PowerCheckAdmission{true,true,true,false}}) {
        runtime.step(driver,m,pair,60000,gate);
        assert(runtime.state()==PowerCheckState::waiting && !driver.starts);
    }
    runtime.step(driver,m,pair,60000,{true,true,true,true});
    assert(driver.starts==1 && driver.submits==1 && runtime.busy());
    Dispatch request{};
    assert(driver.box.take(request));
    assert(std::string_view(request.endpoint.data()).find("/fail")!=std::string_view::npos);
    runtime.step(driver,m,pair,60001,{true,true,false,true});
    assert(driver.box.cancellation().load());
    assert(driver.box.complete(request.request.token,{false,true}));
    runtime.step(driver,m,pair,60002,{true,true,false,true});
    assert(!runtime.busy() && driver.starts==1);
    pair.observed_ms=120000;
    runtime.step(driver,m,pair,120000,{true,true,true,true});
    assert(driver.starts==1 && driver.submits==2 && driver.box.take(request));
    runtime.step(driver,m,pair,119999,{true,true,true,true});
    assert(runtime.state()==PowerCheckState::locked && driver.box.cancellation().load());
    assert(driver.box.complete(request.request.token,{false,true}));
    runtime.step(driver,m,pair,120001,{true,true,true,true});
    assert(!runtime.busy() && runtime.state()==PowerCheckState::locked);
}
void test_start_failure() {
    const auto p=profile();
    PowerCheckRuntime runtime;
    Driver driver;
    driver.available=false;
    assert(runtime.configure(p,true,0));
    runtime.step(driver,{}, {},60000,{true,true,true,true});
    assert(runtime.state()==PowerCheckState::locked && driver.starts==1);
    driver.available=true;
    runtime.step(driver,{}, {},120000,{true,true,true,true});
    assert(driver.starts==1 && driver.submits==0);
}
int main() {
    test_gates();
    test_start_failure();
    std::puts("Power check runtime: PASS (four gates, start-once, cancel/drain, rollback, failure)");
}
