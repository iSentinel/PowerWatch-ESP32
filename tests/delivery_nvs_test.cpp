#include "delivery_nvs.hpp"
#include "delivery_owner.hpp"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace powerwatch;
namespace {
DeliveryRecord disk{}, staged{};
bool missing=false, fail_commit=false, fail_set=false, changed=false;
unsigned reads=0,writes=0,commits=0,opens=0,closes=0;
nvs_open_mode_t mode=NVS_READONLY;
void reset() {
    missing=fail_commit=fail_set=changed=false;
    reads=writes=commits=opens=closes=0;
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.boot_id=1; s.chat_id=-123;
    assert(encode_delivery(s,disk));
}
}
esp_err_t nvs_open(const char* name,nvs_open_mode_t m,nvs_handle_t* h) {
    assert(std::strcmp(name,"pw_telegram")==0);
    ++opens;
    if (missing) return ESP_FAIL;
    mode=m; *h=1;
    return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* size) {
    assert(h==1 && std::strcmp(key,"delivery_v1")==0 && *size==disk.size());
    ++reads;
    if (changed) { *size=1; return ESP_OK; }
    std::memcpy(out,disk.data(),disk.size());
    return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h,const char* key,const void* in,std::size_t size) {
    assert(h==1 && mode==NVS_READWRITE && std::strcmp(key,"delivery_v1")==0);
    assert(size==staged.size());
    ++writes;
    if (fail_set) return ESP_FAIL;
    std::memcpy(staged.data(),in,size);
    return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t h) {
    assert(h==1 && mode==NVS_READWRITE);
    ++commits;
    if (fail_commit) return ESP_FAIL;
    disk=staged;
    return ESP_OK;
}
void nvs_close(nvs_handle_t h) { assert(h==1); ++closes; }

int main() {
    reset();
    DeliveryRecord bytes{};
    DeliveryNvs disabled(false);
    assert(!disabled.read(bytes) && !disabled.write(disk) && opens==0);
    DeliveryNvs store(true);
    assert(!store.write(disk) && opens==0);
    DeliveryOwner<DeliveryNvs> owner(store);
    assert(owner.load(0));
    MessageContext c{};
    c.admitted=c.observation_fresh=true;
    c.current=MainsState::present; c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    const auto plan=owner.prepare(c,1,-123,0);
    assert(plan.action==DeliveryAction::persist_then_send);
    assert(writes==1 && commits==1 && opens==closes);
    DeliveryNvs reboot(true);
    DeliveryOwner<DeliveryNvs> recovery(reboot);
    assert(!recovery.load(0) && recovery.locked());
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
    assert(writes==2 && commits==2 && opens==closes);
    DeliveryState state{};
    assert(decode_delivery(disk,state) && state.message_id==10);
    for (unsigned fault=0;fault<3;++fault) {
        reset();
        DeliveryNvs faulty(true);
        DeliveryOwner<DeliveryNvs> guarded(faulty);
        assert(guarded.load(0));
        fail_commit=fault==0; fail_set=fault==1; changed=fault==2;
        assert(guarded.prepare(c,1,-123,0).action==DeliveryAction::reconcile);
        assert(guarded.locked() && opens==closes);
    }
    reset();
    missing=true;
    DeliveryNvs absent(true);
    assert(!absent.read(bytes) && !absent.write(disk) && writes==0);
    std::puts("Telegram NVS adapter mock QA: PASS (commit, readback, restart, failures)");
}
