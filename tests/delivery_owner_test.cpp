#include "delivery_owner.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;

struct Store {
    DeliveryRecord bytes{};
    bool readable=true, writable=true, corrupt=false, ambiguous=false;
    unsigned writes=0;
    bool read(DeliveryRecord& out) {
        if (!readable) return false;
        out=bytes;
        return true;
    }
    bool write(const DeliveryRecord& in) {
        ++writes;
        if (!writable) return false;
        bytes=in;
        if (corrupt) bytes[10]^=1;
        return !ambiguous;
    }
};

Store initial() {
    Store store;
    DeliveryState state{};
    state.initialized=true; state.bot_id=1; state.chat_id=-123; state.boot_id=9;
    assert(encode_delivery(state,store.bytes));
    return store;
}

void test_preflight_limit() {
    auto store=initial();
    DeliveryOwner<Store> owner(store);
    assert(owner.load(0) && owner.preflight_ready(0));
    assert(owner.preflight_rate_limit(120,1));
    assert(!owner.preflight_ready(120000) && owner.preflight_ready(120001));
    DeliveryState state{};
    assert(decode_delivery(store.bytes,state) && state.cooldown_seconds==120 &&
           state.rate_failures==1 && !state.attempt && !state.acknowledged);
    DeliveryOwner<Store> restarted(store);
    assert(restarted.load(10));
    assert(!restarted.preflight_ready(120009) && restarted.preflight_ready(120010));
    assert(restarted.preflight_rate_limit(1,120010));
    assert(restarted.preflight_ready(180010));
    assert(restarted.preflight_rate_limit(1,180010) && restarted.locked());
    DeliveryOwner<Store> latched(store);
    assert(!latched.load(0));
    auto broken=initial();
    DeliveryOwner<Store> failed(broken);
    assert(failed.load(0));
    broken.writable=false;
    assert(!failed.preflight_rate_limit(60,0) && failed.locked());
    std::puts("Telegram startup cooldown: PASS (persist, restart, latch, failure)");
}
int main() {
    test_preflight_limit();
    using A=DeliveryAction;
    MessageContext c{};
    c.admitted=true; c.observation_fresh=true;
    c.current=MainsState::present; c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    Store empty;
    DeliveryOwner<Store> missing(empty);
    assert(!missing.load(0) && missing.locked());
    assert(missing.prepare(c,9,-123,0).action==A::reconcile && empty.writes==0);
    auto store=initial();
    DeliveryOwner<Store> owner(store);
    assert(owner.load(0));
    auto plan=owner.prepare(c,9,-123,0);
    assert(plan.action==A::persist_then_send && store.writes==1);
    DeliveryState pending{};
    assert(decode_delivery(store.bytes,pending) && pending.pending==MessageIntent::create);
    assert(owner.prepare(c,9,-123,0).action==A::reconcile && store.writes==1);
    // Simulate a power loss before acknowledgement; a new owner cannot replay.
    auto reboot=store;
    DeliveryOwner<Store> recovery(reboot);
    assert(!recovery.load(0) && recovery.locked());
    assert(recovery.prepare(c,9,-123,0).action==A::reconcile && reboot.writes==1);
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
    assert(decode_delivery(store.bytes,pending) && pending.pending==MessageIntent::none);
    assert(pending.message_id==10 && pending.acknowledged==1);
    assert(store.writes==2);
    c.current=MainsState::absent; c.event_sequence=2;
    c.event={SupplyChange::transition,MainsState::present,MainsState::absent,200,false};
    assert(owner.prepare(c,9,-123,0).action==A::persist_ack && store.writes==3);
    c.current=MainsState::present; c.event_sequence=3;
    c.event={SupplyChange::transition,MainsState::absent,MainsState::present,300,false};
    assert(owner.prepare(c,9,-123,59999).action==A::none);
    plan=owner.prepare(c,9,-123,60000);
    assert(plan.action==A::persist_then_send);
    assert(owner.accept(plan.next.attempt,{RetryResult::rate_limited,0,0,120},60001));
    assert(!owner.locked());
    assert(decode_delivery(store.bytes,pending) && pending.pending==MessageIntent::none);
    assert(pending.cooldown_seconds==120 && pending.rate_failures==1);
    auto restart=store;
    DeliveryOwner<Store> reloaded(restart);
    assert(reloaded.load(5));
    assert(reloaded.prepare(c,9,-123,120004).action==A::none);
    assert(reloaded.prepare(c,9,-123,120005).action==A::persist_then_send);
    // A real new boot scope still requires explicit reconciliation.
    auto new_boot=store;
    DeliveryOwner<Store> boot_owner(new_boot);
    assert(boot_owner.load(0));
    assert(boot_owner.prepare(c,10,-123,120000).action==A::reconcile);
    assert(owner.prepare(c,9,-123,180000).action==A::none);
    plan=owner.prepare(c,9,-123,180001);
    assert(plan.action==A::persist_then_send);
    assert(owner.accept(plan.next.attempt,{RetryResult::rate_limited,0,0,1},180002));
    plan=owner.prepare(c,9,-123,240002);
    assert(plan.action==A::persist_then_send);
    assert(owner.accept(plan.next.attempt,{RetryResult::rate_limited,0,0,1},240003));
    assert(owner.locked());
    auto stopped=store;
    DeliveryOwner<Store> latched(stopped);
    assert(!latched.load(0) && latched.locked());
    c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    for (unsigned fault=0;fault<3;++fault) {
        auto bad=initial();
        DeliveryOwner<Store> guarded(bad);
        assert(guarded.load(0));
        bad.writable=fault!=0; bad.corrupt=fault==1; bad.ambiguous=fault==2;
        assert(guarded.prepare(c,9,-123,0).action==A::reconcile);
        assert(guarded.locked());
    }
    auto bad=initial();
    DeliveryOwner<Store> guarded(bad);
    assert(guarded.load(0));
    plan=guarded.prepare(c,9,-123,0);
    bad.writable=false;
    assert(!guarded.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
    assert(guarded.locked());
    assert(decode_delivery(bad.bytes,pending) && pending.pending==MessageIntent::create);
    std::puts("Telegram delivery owner: PASS (commit/readback, crash, ambiguous writes)");
}
