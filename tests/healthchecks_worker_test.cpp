#include "power_check_runtime.hpp"
#include "transport_worker.hpp"
#include "outbound_lease.hpp"
#include "ping_worker.hpp"
#include "shelly_worker.hpp"
#include "freertos/task.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace powerwatch;
namespace {
constexpr IPv4 meter_ip{192,168,1,10},reference_ip{192,168,1,1};
constexpr PowerCheckAdmission admitted{true,true,true,true};
constexpr std::string_view endpoint="https://hc-ping.com/01234567-89ab-cdef-0123-456789abcdef";
struct NoPendingWake {};
void (*entry)(void*)=nullptr;
unsigned starts=0,wakes=0,requests=0;
std::uint64_t now=60000;
bool qualified=true,network=true,clock_ok=true,cleanup=true,exact=true;
bool expect_failure_signal=false;
BoundMeasurement meter{meter_ip,{}};
PairedPingSnapshot pair{meter_ip,reference_ip,PingState::unreachable,
                        PingState::unreachable,60000,false};

bool gate() { return qualified; }
HybridProfile profile() {
    HybridProfile p{};
    p.enabled=p.direct_mains=p.independent_reference=true;
    p.meter=meter_ip; p.reference=reference_ip;
    std::memcpy(p.uuid.data(),"01234567-89ab-cdef-0123-456789abcdef",36);
    return p;
}
void step(PowerCheckRuntime& r) { step_external_power_check(r,admitted,gate); }
void pump() {
    assert(entry && wakes==1);
    try { entry(nullptr); }
    catch (const NoPendingWake&) { return; }
    assert(false);
}
void tick_at(PowerCheckRuntime& r,std::uint64_t time,bool present) {
    now=time; pair.observed_ms=time; meter.snapshot={};
    if (present) {
        meter.snapshot.observation={{{{230,true},{231,true},{229,true}}},now,true};
        meter.snapshot.state=MainsState::present;
        meter.snapshot.published_ms=now;
    }
    step(r);
}
void cancelled_outage(PowerCheckRuntime& r) {
    qualified=false; step(r);
    assert(!starts && !wakes && !requests);
    qualified=true; step(r);
    assert(starts==1 && !wakes && !requests);
    pair.reference_state=PingState::reachable;
    step(r);
    assert(r.busy() && wakes==1);
    qualified=false; ++now; step(r);
    pump();
    assert(!requests);
    step(r);
    assert(!r.busy() && !outbound_https.locked());
    qualified=true;
}
void recovery(PowerCheckRuntime& r) {
    tick_at(r,120000,true);
    assert(r.busy() && wakes==1);
    pump(); step(r);
    assert(requests==1 && !r.busy());
    assert(r.state()==PowerCheckState::running);
}
void cleanup_fault(PowerCheckRuntime& r) {
    // Fresh invalid measurement must suppress the lagging ping evidence.
    now=180000; pair.observed_ms=now;
    meter.snapshot.observation={{{{401,true},{230,true},{230,true}}},now,true};
    meter.snapshot.published_ms=now;
    step(r); assert(!wakes && requests==1);
    expect_failure_signal=true; cleanup=false;
    tick_at(r,180000,false);
    assert(r.busy() && wakes==1);
    pump(); step(r);
    assert(requests==2 && outbound_https.locked());
    assert(r.state()==PowerCheckState::locked);
    tick_at(r,240000,true);
    assert(starts==1 && !wakes && requests==2);
}
}
int xTaskCreate(void (*fn)(void*),const char* name,unsigned stack,void* arg,
                unsigned priority,TaskHandle_t* out) {
    assert(std::string_view(name)=="pw_https" && stack==8192 && !arg && priority==3);
    ++starts; entry=fn; *out=&starts;
    return pdPASS;
}
void xTaskNotifyGive(TaskHandle_t handle) {
    assert(handle==&starts); ++wakes;
}
unsigned ulTaskNotifyTake(int clear,unsigned wait) {
    assert(clear==pdTRUE && wait==portMAX_DELAY);
    if (!wakes) throw NoPendingWake{};
    const auto n=wakes; wakes=0; return n;
}
std::int64_t esp_timer_get_time() { return static_cast<std::int64_t>(now*1000); }
namespace powerwatch {
bool station_ready() { return network; }
bool clock_plausible() { return clock_ok; }
BoundMeasurement bound_shelly_snapshot() { return meter; }
PairedPingSnapshot paired_ping_snapshot() { return pair; }
HttpsResult https_get(const char* url,bool net,bool time,const std::atomic_bool& cancel,
                      HttpsLiveGate live) {
    assert(net && time && live);
    if (cancel.load() || !live()) return {ESP_ERR_INVALID_STATE,0,0,0,false,false,true};
    const std::string_view actual=url;
    if (expect_failure_signal) {
        assert(actual.size()==endpoint.size()+5 && actual.substr(0,endpoint.size())==endpoint &&
               actual.substr(endpoint.size())=="/fail");
    } else assert(actual==endpoint);
    ++requests;
    return {ESP_OK,200,2,0,false,exact,cleanup};
}
}
int main(int argc,char** argv) {
    PowerCheckRuntime r;
    assert(r.configure(profile(),true,0));
    cancelled_outage(r);
    if (argc==2 && std::string_view(argv[1])=="--bad-reply") {
        exact=false; recovery(r);
        tick_at(r,180000,true);
        tick_at(r,240000,false);
        assert(requests==1 && !wakes && !r.busy() && !outbound_https.locked());
        std::puts("Healthchecks worker invalid application reply: PASS");
        return 0;
    }
    assert(argc==1);
    recovery(r); cleanup_fault(r);
    std::puts("Healthchecks worker integration: PASS (actual adapter, worker, mailbox, cancellation, recovery, invalid sample, cleanup lock)");
}
