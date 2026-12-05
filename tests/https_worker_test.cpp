#include "transport_worker.hpp"
#include "outbound_lease.hpp"
#include "freertos/task.h"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace powerwatch;
namespace {
struct NoPendingWake {};
void (*entry)(void*)=nullptr;
unsigned starts=0,wakes=0,exchanges=0;
bool qualified=true,network=true,clock_ok=true,cleanup=true,create_ok=true;
bool gate() { return qualified; }
bool other_gate() { return true; }
Dispatch job(std::uint64_t token) {
    Dispatch d{};
    d.request={RequestAction::start,Service::healthchecks,token};
    assert(endpoint_join(d.endpoint,"https://example.invalid/","fixture"));
    return d;
}
void pump() {
    assert(entry && wakes==1);
    try { entry(nullptr); }
    catch (const NoPendingWake&) { return; }
    assert(false);
}
void finish(std::uint64_t token,bool ok,bool clean=true) {
    Completion c{};
    assert(poll_transport(c) && c.token==token);
    assert(c.report.transport_ok==ok && c.report.cleanup_ok==clean);
    assert(!poll_transport(c));
}
}
std::int64_t esp_timer_get_time() { return 60000000; }
int xTaskCreate(void (*fn)(void*),const char*,unsigned,void*,unsigned,TaskHandle_t* out) {
    ++starts;
    if (!create_ok) return 0;
    entry=fn;
    *out=&starts;
    return pdPASS;
}
void xTaskNotifyGive(TaskHandle_t handle) {
    assert(handle==&starts);
    ++wakes;
}
unsigned ulTaskNotifyTake(int clear,unsigned wait) {
    assert(clear==pdTRUE && wait==portMAX_DELAY);
    if (!wakes) throw NoPendingWake{};
    const auto n=wakes;
    wakes=0;
    return n;
}
namespace powerwatch {
bool station_ready() { return network; }
bool clock_plausible() { return clock_ok; }
HttpsResult https_get(const char* url,bool net,bool time,const std::atomic_bool& cancel,
                      HttpsLiveGate live) {
    assert(std::string_view(url)=="https://example.invalid/fixture");
    assert(net && time && live);
    if (cancel.load() || !live()) return {ESP_ERR_INVALID_STATE,0,0,0,false,false,true};
    ++exchanges;
    return {ESP_OK,200,2,0,false,true,cleanup};
}
}
namespace {
void startup() {
    qualified=false;
    assert(start_transport_worker(true,gate)==ESP_ERR_INVALID_STATE);
    qualified=true;
    assert(start_transport_worker(false,gate)==ESP_ERR_INVALID_STATE);
    assert(start_transport_worker(true)==ESP_ERR_INVALID_STATE);
    assert(!submit_transport(job(1),true,true,gate) && starts==0);
    assert(start_transport_worker(true,gate)==ESP_OK && starts==1);
    assert(start_transport_worker(true,other_gate)==ESP_ERR_INVALID_STATE && starts==1);
    assert(!submit_transport(job(1),true,true));
    assert(!submit_transport(job(1),true,true,other_gate));
    assert(wakes==0 && exchanges==0);

}
void revoke() {
    for (unsigned mode=0;mode<4;++mode) {
        auto d=job(mode+1);
        assert(submit_transport(d,true,true,gate));
        assert(!submit_transport(d,true,true,gate));
        if (mode==0) qualified=false;
        if (mode==1) network=false;
        if (mode==2) clock_ok=false;
        if (mode==3) assert(cancel_transport(d.request.token));
        pump();
        finish(d.request.token,false);
        assert(exchanges==0);
        qualified=network=clock_ok=true;
    }
}
void contention_and_cleanup() {
    {
        OutboundArbiter::Lease busy(outbound_https);
        assert(busy && submit_transport(job(5),true,true,gate));
        pump(); finish(5,false);
        assert(exchanges==0);
    }
    qualified=false;
    assert(!submit_transport(job(6),true,true,other_gate));
    assert(!submit_transport(job(6),true,true,gate)); // immutable original callback
    qualified=true;
    assert(submit_transport(job(6),true,true,gate));
    pump(); finish(6,true);
    assert(exchanges==1);
    cleanup=false;
    assert(submit_transport(job(7),true,true,gate));
    pump(); finish(7,true,false);
    assert(exchanges==2 && outbound_https.locked());
    assert(!submit_transport(job(8),true,true,gate));
    assert(!cancel_transport(7));
}
}
int main(int argc,char** argv) {
    if (argc==2 && std::string_view(argv[1])=="--start-failure") {
        create_ok=false;
        assert(start_transport_worker(true,gate)==ESP_ERR_NO_MEM);
        create_ok=true;
        assert(start_transport_worker(true,gate)==ESP_ERR_INVALID_STATE);
        assert(starts==1 && !submit_transport(job(1),true,true,gate));
        std::puts("HTTPS worker task creation failure: PASS");
        return 0;
    }
    assert(argc==1);
    startup(); revoke(); contention_and_cleanup();
    std::puts("HTTPS worker mock: PASS (startup, queued revocation, cancellation, lease, cleanup)");
}
