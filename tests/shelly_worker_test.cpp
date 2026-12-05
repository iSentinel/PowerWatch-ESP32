#include "shelly_worker.hpp"
#include "freertos/task.h"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace powerwatch;
namespace {
constexpr IPv4 meter{192,168,1,10};
std::uint64_t now=1,last_read=0;
void (*entry)(void*)=nullptr;
unsigned starts=0,reads=0,delays=0,network_stage=0;
bool create_ok=true,network=true,deleted=false,critical=false;
const char* password_buffer=nullptr;

void expect_state(MainsState state,std::uint64_t event) {
    const auto s=bound_shelly_snapshot();
    assert(s.target==meter && s.snapshot.state==state);
    assert(s.snapshot.last_event.sequence==event);
    assert(shelly_worker_snapshot().state==state);
}

void startup() {
    assert(!bound_shelly_snapshot().snapshot.observation.received);
    assert(start_shelly_worker(meter,false,{"realm","fixture",true})==ESP_ERR_INVALID_STATE);
    assert(start_shelly_worker({8,8,8,8},true,{"realm","fixture",true})==ESP_ERR_INVALID_ARG);
    assert(start_shelly_worker(meter,true,{"realm","fixture",false})==ESP_ERR_INVALID_ARG);
    assert(start_shelly_worker(meter,true,{"realm","",true})==ESP_ERR_INVALID_ARG);
    assert(starts==0);
    char secret[]="fixture";
    assert(start_shelly_worker(meter,true,{"realm",secret,true})==ESP_OK);
    secret[0]='x';
    assert(start_shelly_worker(meter,true,{"realm","other",true})==ESP_ERR_INVALID_STATE);
    assert(starts==1 && reads==0 && entry);
}

void finish() {
    entry(nullptr);
    assert(deleted && reads==8 && network_stage==2);
    expect_state(MainsState::unknown,4);
    const auto snapshot=bound_shelly_snapshot().snapshot;
    assert(snapshot.locked && !snapshot.observation.received);
    assert(snapshot.last_event.event.continuity_lost);
    assert(password_buffer);
    for (unsigned i=0;i<129;++i) assert(password_buffer[i]==0);
    assert(start_shelly_worker(meter,true,{"realm","fixture",true})==ESP_ERR_INVALID_STATE);
}
}
void portENTER_CRITICAL(portMUX_TYPE* lock) {
    assert(!critical && !lock->held);
    critical=lock->held=true;
}
void portEXIT_CRITICAL(portMUX_TYPE* lock) {
    assert(critical && lock->held);
    critical=lock->held=false;
}
std::int64_t esp_timer_get_time() { return static_cast<std::int64_t>(now*1000); }
int xTaskCreate(void (*fn)(void*),const char* name,unsigned stack,void* arg,
                unsigned priority,TaskHandle_t* out) {
    assert(!critical && std::string_view(name)=="pw_shelly" &&
           stack==8192 && !arg && priority==3);
    ++starts;
    if (!create_ok) return 0;
    entry=fn; *out=&starts;
    return pdPASS;
}
void vTaskDelay(unsigned ticks) {
    assert(!critical && ticks==100 && ++delays<500);
    if (reads==3 && network_stage==0) {
        expect_state(MainsState::present,1);
        network=false;
        expect_state(MainsState::unknown,1); // reader checks current admission
        assert(!bound_shelly_snapshot().snapshot.observation.received);
        network_stage=1;
    } else if (network_stage==1) {
        assert(reads==3);
        expect_state(MainsState::unknown,2);
        assert(bound_shelly_snapshot().snapshot.last_event.event.continuity_lost);
        network=true;
        network_stage=2;
    } else if (reads==4) {
        expect_state(MainsState::unknown,2);
        assert(!bound_shelly_snapshot().snapshot.observation.received);
    } else if (reads==7) {
        expect_state(MainsState::present,3);
        assert(bound_shelly_snapshot().snapshot.last_event.event.continuity_lost);
    }
    now+=ticks;
}
void vTaskDelete(TaskHandle_t handle) {
    assert(!critical && !handle && !deleted);
    deleted=true;
}
namespace powerwatch {
bool station_local_target(const IPv4& address) {
    assert(!critical);
    return address==meter && network;
}
ShellyResult read_shelly(const IPv4& address,bool opt_in,
                         const std::atomic_bool& cancel,ShellyAuth auth) {
    assert(!critical && address==meter && network && opt_in && !cancel.load());
    assert(auth.required && auth.realm=="realm" && auth.password=="fixture");
    password_buffer=auth.password.data();
    assert(!reads || now-last_read>=5000);
    ++reads; last_read=now;
    if (reads==4) return {};
    ShellyResult result;
    result.error=ESP_OK;
    result.status=200;
    result.cleanup_ok=reads!=8;
    result.reading={{{{{230,true},{231,true},{229,true}}},now,true},ShellyDecode::ok};
    return result;
}
}
int main(int argc,char** argv) {
    if (argc==2 && std::string_view(argv[1])=="--start-failure") {
        create_ok=false;
        assert(start_shelly_worker(meter,true,{"realm","fixture",true})==ESP_ERR_NO_MEM);
        create_ok=true;
        assert(start_shelly_worker(meter,true,{"realm","fixture",true})==ESP_ERR_INVALID_STATE);
        assert(starts==1 && !entry && !reads);
        std::puts("Shelly worker task creation failure: PASS");
        return 0;
    }
    assert(argc==1);
    startup(); finish();
    std::puts("Shelly worker mock: PASS (startup, cadence, Wi-Fi gap, RPC failure, recovery, cleanup lock)");
}
