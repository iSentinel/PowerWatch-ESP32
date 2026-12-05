#include "power_check_runtime.hpp"
#include "transport_worker.hpp"
#include "ping_worker.hpp"
#include "shelly_worker.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace powerwatch;
namespace {
constexpr IPv4 meter_ip{192,168,1,10},reference_ip{192,168,1,1};
constexpr PowerCheckAdmission admitted{true,true,true,true};
std::uint64_t now=60000;
bool network=true,clock_ok=true,qualified=true;
unsigned starts=0,submits=0;
HttpsLiveGate bound_gate=nullptr;
TransportMailbox box;
BoundMeasurement meter{meter_ip,{}};
PairedPingSnapshot pair{meter_ip,reference_ip,PingState::unreachable,
                        PingState::reachable,60000,false};

bool gate() { return qualified; }
HybridProfile profile() {
    HybridProfile p{};
    p.enabled=p.direct_mains=p.independent_reference=true;
    p.meter=meter_ip; p.reference=reference_ip;
    std::memcpy(p.uuid.data(),"01234567-89ab-cdef-0123-456789abcdef",36);
    return p;
}
void step(PowerCheckRuntime& r) {
    step_external_power_check(r,admitted,gate);
}
void refresh(std::uint64_t time) {
    now=time; pair.observed_ms=time;
}
void complete(PowerCheckRuntime& r,Dispatch request,bool ok) {
    assert(box.complete(request.request.token,{ok,true,false,ok,ok?200:0,0}));
    step(r);
    assert(!r.busy());
}
void measured_present() {
    meter.snapshot.observation={{{{230,true},{230,true},{230,true}}},now,true};
    meter.snapshot.state=MainsState::present;
    meter.snapshot.published_ms=now;
}
void initial_gates(PowerCheckRuntime& r) {
    step_external_power_check(r,admitted);
    assert(!starts);
    qualified=false; step(r); qualified=true;
    clock_ok=false; step(r); clock_ok=true;
    network=false; step(r); network=true;
    assert(!starts && !submits && r.state()==PowerCheckState::waiting);
}
void outage_and_recovery(PowerCheckRuntime& r) {
    // Both targets unreachable cannot justify a power failure.
    pair.reference_state=PingState::unreachable;
    step(r);
    assert(starts==1 && !submits && !r.busy());
    pair.reference_state=PingState::reachable;
    step(r);
    Dispatch request{};
    assert(submits==1 && r.busy() && box.take(request));
    assert(request.request.service==Service::healthchecks);
    assert(std::string_view(request.endpoint.data())==
           "https://hc-ping.com/01234567-89ab-cdef-0123-456789abcdef/fail");
    qualified=false;
    ++now; step(r);
    assert(box.cancellation().load());
    complete(r,request,false);
    qualified=true;
    refresh(120000);
    measured_present();
    step(r);
    assert(submits==2 && box.take(request));
    assert(std::string_view(request.endpoint.data())==
           "https://hc-ping.com/01234567-89ab-cdef-0123-456789abcdef");
    complete(r,request,true);
}
void ambiguous_measurements(PowerCheckRuntime& r) {
    refresh(180000);
    meter.snapshot={};
    pair.reference=IPv4{192,168,1,2};
    step(r); assert(submits==2);
    pair.reference=reference_ip;
    pair.observed_ms=0;
    step(r); assert(submits==2);
    pair.observed_ms=now;
    measured_present();
    meter.snapshot.observation.phases[0].volts=401;
    step(r); assert(submits==2);
    meter.snapshot.locked=true;
    step(r); assert(submits==2);
    meter.snapshot={};
    step(r);
    Dispatch request{};
    assert(submits==3 && box.take(request));
    assert(box.complete(request.request.token,{false,false}));
    step(r);
    assert(r.state()==PowerCheckState::locked);
    refresh(240000); step(r);
    assert(starts==1 && submits==3);
}
}
std::int64_t esp_timer_get_time() { return static_cast<std::int64_t>(now*1000); }
namespace powerwatch {
bool station_ready() { return network; }
bool clock_plausible() { return clock_ok; }
BoundMeasurement bound_shelly_snapshot() { return meter; }
PairedPingSnapshot paired_ping_snapshot() { return pair; }
esp_err_t start_transport_worker(bool enabled,HttpsLiveGate callback) {
    assert(enabled && callback==gate && callback() && network && clock_ok);
    ++starts; bound_gate=callback; return ESP_OK;
}
bool submit_transport(const Dispatch& d,bool net,bool time,HttpsLiveGate callback) {
    assert(net && time && callback==bound_gate && callback() && network && clock_ok);
    ++submits; return box.submit(d);
}
bool cancel_transport(std::uint64_t token) { return box.cancel(token); }
bool poll_transport(Completion& result) { return box.poll(result); }
}
int main() {
    PowerCheckRuntime r;
    RuntimeSupervisor svitlobot;
    assert(!svitlobot.configure(Service::svitlobot,true,60000,0));
    assert(!r.configure(profile(),false,0));
    assert(r.configure(profile(),true,0));
    initial_gates(r);
    outage_and_recovery(r);
    ambiguous_measurements(r);
    std::puts("Power check adapter: PASS (qualification, exact targets, fail/recover, cancellation, invalid sample, cleanup lock; SvitloBot denied)");
}
