#include "delivery_nvs.hpp"
#include "delivery_owner.hpp"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
using namespace powerwatch;
namespace {
DeliveryRecord disk{}, staged{};
bool missing=false, fail_commit=false, fail_set=false, changed=false, bad_readback=false;
bool absent_key=false, probe_error=false, appears=false;
unsigned probes=0;
unsigned reads=0,writes=0,commits=0,opens=0,closes=0;
nvs_open_mode_t mode=NVS_READONLY;
void reset() {
    missing=fail_commit=fail_set=changed=bad_readback=false;
    absent_key=probe_error=appears=false; probes=0;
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
    assert(h==1 && std::strcmp(key,"delivery_v1")==0);
    if (!out) {
        ++probes;
        if (probe_error) return ESP_FAIL;
        if (absent_key && !(appears && probes==2)) return ESP_ERR_NVS_NOT_FOUND;
        *size=disk.size();
        return ESP_OK;
    }
    assert(*size==disk.size());
    if (absent_key) return ESP_ERR_NVS_NOT_FOUND;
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
    disk=staged; absent_key=false;
    if (bad_readback) disk[0]^=1;
    return ESP_OK;
}
void nvs_close(nvs_handle_t h) { assert(h==1); ++closes; }

void test_rebind() {
    using R=RebindCommit;
    reset();
    DeliveryState s{};
    assert(decode_delivery(disk,s));
    s.message_id=42; s.attempt=7; s.acknowledged=4;
    s.cooldown_seconds=120; s.rate_failures=2;
    assert(encode_delivery(s,disk));
    const auto reviewed=disk;
    {
        DeliveryNvs maintenance(true);
        assert(maintenance.rebind(reviewed,2,-123,1,false)==R::denied && opens==0);
        assert(maintenance.rebind(reviewed,2,-123,1,true)==R::committed);
        assert(writes==1 && commits==1 && opens==closes);
        assert(decode_delivery(disk,s) && s.boot_id==2 && s.message_id==42 &&
               s.acknowledged==0 && s.attempt==7 && s.cooldown_seconds==120 &&
               s.rate_failures==2);
        DeliveryRecord bytes{};
        assert(!maintenance.read(bytes));
        assert(maintenance.rebind(disk,3,-123,1,true)==R::denied);
    }
    DeliveryNvs new_owner(true);
    DeliveryOwner<DeliveryNvs> owner(new_owner);
    assert(owner.load(5) && owner.scope_matches(2,-123,1));
    MessageContext c{};
    c.admitted=c.observation_fresh=true; c.current=MainsState::present;
    c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,10,false};
    assert(owner.prepare(c,2,-123,120004).action==DeliveryAction::none);
    assert(owner.prepare(c,2,-123,120005).next.pending==MessageIntent::edit);
}
void test_rebind_faults() {
    using R=RebindCommit;
    for (unsigned i=0;i<5;++i) {
        reset();
        auto reviewed=disk;
        if (i==0) reviewed[0]^=1;
        fail_set=i==1; fail_commit=i==2; bad_readback=i==3;
        if (i==4) {
            DeliveryState s{};
            assert(decode_delivery(disk,s));
            // The attempt counter is used up: only this still needs a person.
            s.attempt=std::numeric_limits<std::uint64_t>::max();
            assert(encode_delivery(s,disk)); reviewed=disk;
        }
        DeliveryNvs store(true);
        const auto expected=i==0?R::denied:i==4?R::manual_reconciliation:R::uncertain;
        assert(store.rebind(reviewed,2,-123,1,true)==expected);
        assert(writes==(i>0 && i<4?1:0) && opens==closes);
        const auto prior=writes;
        assert(store.rebind(reviewed,2,-123,1,true)==R::denied && writes==prior);
    }
}

void test_initialization() {
    using R=InitCommit;
    reset(); absent_key=true;
    {
        DeliveryNvs fresh(true);
        assert(fresh.initialize(2,-123,1,false,true)==R::denied && !opens);
        assert(fresh.initialize(2,-123,1,true,false)==R::denied && !opens);
        assert(fresh.initialize(2,-123,1,true,true)==R::committed);
        assert(writes==1 && commits==1 && probes==2 && opens==closes);
        DeliveryState s{};
        assert(decode_delivery(disk,s) && s.boot_id==2 && s.bot_id==1 &&
               s.chat_id==-123 && !s.message_id && !s.attempt && !s.acknowledged);
        assert(fresh.initialize(3,-123,1,true,true)==R::denied);
        DeliveryRecord bytes{};
        assert(!fresh.read(bytes));
    }
    DeliveryRecord bytes{};
    DeliveryNvs next(true);
    assert(next.read(bytes) && bytes==disk);
}
void test_init_faults() {
    using R=InitCommit;
    for (unsigned i=0;i<8;++i) {
        reset();
        absent_key=i>=2;
        if(i==1) disk[0]^=1; // Existing corrupt data is never overwritten.
        probe_error=i==2; appears=i==3;
        fail_set=i==4; fail_commit=i==5; bad_readback=i==6;
        missing=i==7;
        const auto before=disk;
        DeliveryNvs store(true);
        const auto expected=i<2||i==3?R::exists:
            i==2||i==7?R::denied:R::uncertain;
        assert(store.initialize(2,-123,1,true,true)==expected);
        assert(writes==(i>=4 && i<=6?1:0));
        if(i!=6) assert(disk==before);
        const auto prior=writes;
        assert(store.initialize(2,-123,1,true,true)==R::denied && writes==prior);
    }
}

void test_exclusive_access() {
    reset();
    const auto reviewed=disk;
    DeliveryRecord bytes{};
    {
        DeliveryNvs owner(true);
        assert(owner.read(bytes));
        const auto prior=opens;
        DeliveryNvs contender(true), init(true), rebind(true);
        assert(!contender.read(bytes));
        assert(init.initialize(2,-123,1,true,true)==InitCommit::denied);
        assert(rebind.rebind(reviewed,2,-123,1,true)==RebindCommit::denied);
        std::thread rival([] {
            DeliveryNvs second(true);
            DeliveryRecord value{};
            assert(!second.read(value));
        });
        rival.join();
        assert(opens==prior && !writes);
        assert(owner.read(bytes));
    }
    DeliveryNvs next(true);
    assert(next.read(bytes) && bytes==reviewed);
    std::puts("Telegram NVS exclusive ownership: PASS");
}

int main() {
    reset();
    DeliveryRecord bytes{};
    DeliveryNvs disabled(false);
    assert(!disabled.read(bytes) && !disabled.write(disk) && opens==0);
    MessageContext c{};
    {
        DeliveryNvs store(true);
        assert(!store.write(disk) && opens==0);
        DeliveryOwner<DeliveryNvs> owner(store);
        assert(owner.load(0));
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
    }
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
    {
        DeliveryNvs absent(true);
        assert(!absent.read(bytes) && !absent.write(disk) && writes==0);
    }
    test_rebind(); test_rebind_faults();
    test_initialization(); test_init_faults();
    test_exclusive_access();
    std::puts("Telegram NVS adapter mock QA: PASS (commit, readback, restart, rebind, fresh-only init, failures)");
}
