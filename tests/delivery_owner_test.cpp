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
    assert(restarted.preflight_rate_limit(1,120010));  // second in a row: 5 minutes
    assert(!restarted.preflight_ready(420009) && restarted.preflight_ready(420010));
    assert(restarted.preflight_rate_limit(1,420010) && !restarted.locked());
    DeliveryOwner<Store> reloaded(store);
    assert(reloaded.load(0));  // three in a row no longer lock the bot
    auto broken=initial();
    DeliveryOwner<Store> failed(broken);
    assert(failed.load(0));
    broken.writable=false;
    assert(!failed.preflight_rate_limit(60,0) && failed.locked());
    std::puts("Telegram startup cooldown: PASS (persist, restart, growing pause, failure)");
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
    // Simulate a power loss before acknowledgement: the next owner keeps
    // the unfinished create, sends nothing and waits for the admin.
    auto reboot=store;
    DeliveryOwner<Store> recovery(reboot);
    assert(recovery.load(0) && !recovery.locked() && reboot.writes==1);
    assert(recovery.waiting_for_admin());
    assert(recovery.prepare(c,9,-123,3600000).action==A::none && reboot.writes==1);
    CreateCode code{};
    assert(recovery.create_code(code));
    assert(!recovery.resolve_create(false,"/resend",3600000) && recovery.waiting_for_admin());
    assert(recovery.resolve_create(false,code.data(),3600000) && !recovery.waiting_for_admin());
    DeliveryState closed{};
    assert(decode_delivery(reboot.bytes,closed) && closed.pending==MessageIntent::none);
    assert(closed.acknowledged==0 && closed.cooldown_seconds==60);
    assert(recovery.prepare(c,9,-123,3659999).action==A::none);
    assert(recovery.prepare(c,9,-123,3660000).action==A::persist_then_send);
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
    assert(decode_delivery(store.bytes,pending) && pending.pending==MessageIntent::none);
    assert(pending.message_id==10 && pending.acknowledged==1);
    assert(store.writes==2);
    // Power went off: a new message after the pause.
    c.current=MainsState::absent; c.event_sequence=2;
    c.event={SupplyChange::transition,MainsState::present,MainsState::absent,200,false};
    assert(owner.prepare(c,9,-123,59999).action==A::none);
    plan=owner.prepare(c,9,-123,60000);
    assert(plan.action==A::persist_then_send && plan.next.pending==MessageIntent::create);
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
    // More failures only make the pause longer; the bot never locks.
    assert(owner.prepare(c,9,-123,180000).action==A::none);
    plan=owner.prepare(c,9,-123,180001);
    assert(owner.accept(plan.next.attempt,{RetryResult::rate_limited,0,0,1},180002));
    assert(owner.prepare(c,9,-123,480001).action==A::none);
    plan=owner.prepare(c,9,-123,480002);
    assert(owner.accept(plan.next.attempt,{RetryResult::rejected,0,0,0},480003));
    assert(!owner.locked() && decode_delivery(store.bytes,pending));
    assert(pending.rate_failures==3 && pending.cooldown_seconds==failure_pause(3));
    plan=owner.prepare(c,9,-123,480003+1800000);
    // A new message with no clear answer stays open for the admin.
    assert(owner.accept(plan.next.attempt,{RetryResult::uncertain,0,0,0},2280004));
    assert(!owner.locked() && owner.waiting_for_admin() && decode_delivery(store.bytes,pending));
    assert(pending.pending==MessageIntent::create);
    assert(owner.prepare(c,9,-123,4000000).action==A::none);
    assert(owner.create_code(code));
    assert(owner.resolve_create(false,code.data(),4000001) && decode_delivery(store.bytes,pending));
    assert(pending.pending==MessageIntent::none && pending.acknowledged==1);
    auto later=store;
    DeliveryOwner<Store> next_boot(later);
    assert(next_boot.load(0));
    plan=owner.prepare(c,9,-123,2280004+1800000);
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,11,0},4080005));
    assert(decode_delivery(store.bytes,pending) && pending.rate_failures==0 &&
           pending.message_id==11 && pending.acknowledged==2);
    // Power is back; then a voltage edit that Telegram calls "not modified".
    c.current=MainsState::present; c.event_sequence=3;
    c.event={SupplyChange::transition,MainsState::absent,MainsState::present,300,false};
    plan=owner.prepare(c,9,-123,4140005);
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,12,0},4140006));
    plan=owner.prepare(c,9,-123,4200006);
    assert(plan.action==A::persist_then_send && plan.next.pending==MessageIntent::edit);
    assert(owner.accept(plan.next.attempt,{RetryResult::unchanged,0,0,0},4200007));
    assert(decode_delivery(store.bytes,pending) && pending.message_id==12 && pending.acknowledged==3);
    // A rejected edit forgets the message, so the next post is new.
    plan=owner.prepare(c,9,-123,4260007);
    assert(plan.next.pending==MessageIntent::edit);
    assert(owner.accept(plan.next.attempt,{RetryResult::rejected,0,0,0},4260008));
    assert(decode_delivery(store.bytes,pending) && pending.message_id==0);
    plan=owner.prepare(c,9,-123,4320008);
    assert(plan.next.pending==MessageIntent::create);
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
    std::puts("Telegram delivery owner: PASS (commit/readback, crash recovery, pauses, ambiguous writes)");
}
