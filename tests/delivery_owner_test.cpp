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
    state.initialized=true; state.chat_id=-123; state.boot_id=9;
    assert(encode_delivery(state,store.bytes));
    return store;
}

int main() {
    using A=DeliveryAction;
    MessageContext c{};
    c.admitted=true; c.observation_fresh=true;
    c.current=MainsState::present; c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    Store empty;
    DeliveryOwner<Store> missing(empty);
    assert(!missing.load() && missing.locked());
    assert(missing.prepare(c,9,-123).action==A::reconcile && empty.writes==0);
    auto store=initial();
    DeliveryOwner<Store> owner(store);
    assert(owner.load());
    auto plan=owner.prepare(c,9,-123);
    assert(plan.action==A::persist_then_send && store.writes==1);
    DeliveryState pending{};
    assert(decode_delivery(store.bytes,pending) && pending.pending==MessageIntent::create);
    assert(owner.prepare(c,9,-123).action==A::reconcile && store.writes==1);
    // Simulate a power loss before acknowledgement; a new owner cannot replay.
    auto reboot=store;
    DeliveryOwner<Store> recovery(reboot);
    assert(!recovery.load() && recovery.locked());
    assert(recovery.prepare(c,9,-123).action==A::reconcile && reboot.writes==1);
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0}));
    assert(decode_delivery(store.bytes,pending) && pending.pending==MessageIntent::none);
    assert(pending.message_id==10 && pending.acknowledged==1);
    assert(store.writes==2);
    c.current=MainsState::absent; c.event_sequence=2;
    c.event={SupplyChange::transition,MainsState::present,MainsState::absent,200,false};
    assert(owner.prepare(c,9,-123).action==A::persist_ack && store.writes==3);
    c.current=MainsState::present; c.event_sequence=3;
    c.event={SupplyChange::transition,MainsState::absent,MainsState::present,300,false};
    plan=owner.prepare(c,9,-123);
    assert(plan.action==A::persist_then_send);
    assert(!owner.accept(plan.next.attempt,{RetryResult::rate_limited,0,0,120}));
    assert(owner.locked());
    assert(decode_delivery(store.bytes,pending) && pending.pending==MessageIntent::create);
    c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    for (unsigned fault=0;fault<3;++fault) {
        auto bad=initial();
        DeliveryOwner<Store> guarded(bad);
        assert(guarded.load());
        bad.writable=fault!=0; bad.corrupt=fault==1; bad.ambiguous=fault==2;
        assert(guarded.prepare(c,9,-123).action==A::reconcile);
        assert(guarded.locked());
    }
    auto bad=initial();
    DeliveryOwner<Store> guarded(bad);
    assert(guarded.load());
    plan=guarded.prepare(c,9,-123);
    bad.writable=false;
    assert(!guarded.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0}));
    assert(guarded.locked());
    assert(decode_delivery(bad.bytes,pending) && pending.pending==MessageIntent::create);
    std::puts("Telegram delivery owner: PASS (commit/readback, crash, ambiguous writes)");
}
