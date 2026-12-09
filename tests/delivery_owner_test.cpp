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
MessageContext measured_event(std::uint64_t seq,MainsState previous,
                              MainsState current,std::uint64_t at) {
    MessageContext c{};
    c.admitted=true; c.observation_fresh=true; c.publish_nonpresent=true;
    c.current=current; c.event_sequence=seq;
    c.event={seq==1?SupplyChange::baseline:SupplyChange::transition,
             previous,current,at,false};
    return c;
}

void short_outage(bool expired) {
    using A=DeliveryAction;
    auto store=initial();
    DeliveryOwner<Store> owner(store);
    assert(owner.load(0));
    auto c=measured_event(1,MainsState::unknown,MainsState::present,0);
    auto plan=owner.prepare(c,9,-123,0);
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
    c=measured_event(2,MainsState::present,MainsState::absent,15000);
    assert(owner.prepare(c,9,-123,15000).action==A::none && store.writes==2);
    assert(owner.prepare(c,9,-123,20000).action==A::none && store.writes==2);
    c=measured_event(3,MainsState::absent,MainsState::present,30000);
    plan=owner.prepare(c,9,-123,expired?60000:30000);
    if (!expired) {
        assert(plan.action==A::none && store.writes==3);
        DeliveryState consumed{};
        assert(decode_delivery(store.bytes,consumed));
        assert(consumed.acknowledged==2 && consumed.message_id==10);
        assert(consumed.pending==MessageIntent::none && consumed.attempt==1);
        assert(owner.prepare(c,9,-123,59999).action==A::none);
        plan=owner.prepare(c,9,-123,60000);
    }
    assert(plan.action==A::persist_then_send && plan.next.pending==MessageIntent::create);
    assert(plan.next.acknowledged==2 && plan.next.pending_sequence==3);
    assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,11,0},60000));
    DeliveryState final{};
    assert(decode_delivery(store.bytes,final) && final.acknowledged==3 &&
           final.message_id==11 && final.pending==MessageIntent::none);
}

void short_outage_rejections() {
    using A=DeliveryAction;
    for (unsigned fault=0;fault<5;++fault) {
        auto store=initial();
        DeliveryOwner<Store> owner(store);
        assert(owner.load(0));
        auto c=measured_event(1,MainsState::unknown,MainsState::present,0);
        auto plan=owner.prepare(c,9,-123,0);
        assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
        c=measured_event(2,MainsState::present,MainsState::absent,15000);
        if (fault!=0) assert(owner.prepare(c,9,-123,15000).action==A::none);
        auto next=measured_event(3,MainsState::absent,MainsState::present,30000);
        if (fault==1) next.event.continuity_lost=true;
        if (fault==2) next.event_sequence=4;
        if (fault==3) { next=c; next.event.observed_ms=16000; }
        if (fault==4) store.writable=false;
        assert(owner.prepare(next,9,-123,30000).action==A::reconcile);
        assert(owner.locked());
        DeliveryState saved{};
        assert(decode_delivery(store.bytes,saved) && saved.acknowledged==1 &&
               saved.message_id==10 && saved.pending==MessageIntent::none);
    }
}

void diagnostic_edit() {
    using A=DeliveryAction;
    for (unsigned fault=0;fault<4;++fault) {
        auto store=initial();
        DeliveryOwner<Store> owner(store);
        assert(owner.load(0));
        assert(owner.prepare_diagnostic(9,-123,0).action==A::none && !store.writes);
        auto c=measured_event(1,MainsState::unknown,MainsState::present,0);
        auto plan=owner.prepare(c,9,-123,0);
        assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
        assert(owner.prepare_diagnostic(9,-123,59999).action==A::none);
        if (fault==1) store.writable=false;
        plan=owner.prepare_diagnostic(9,fault==2?-124:-123,60000);
        if (fault==1 || fault==2) {
            assert(plan.action==A::reconcile && owner.locked());
            continue;
        }
        assert(plan.action==A::persist_then_send && plan.next.pending==MessageIntent::edit);
        assert(plan.next.message_id==10 && plan.next.pending_sequence==1);
        auto reboot=store;
        DeliveryOwner<Store> recovery(reboot);
        assert(!recovery.load(0));
        assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,fault==3?11:10,0},
                            60000)==(fault==0));
        DeliveryState saved{};
        assert(decode_delivery(store.bytes,saved) && saved.acknowledged==1 &&
               saved.message_id==10);
        assert(saved.pending==(fault==0?MessageIntent::none:MessageIntent::edit));
    }
}

void rebaseline_retry() {
    using A=DeliveryAction;
    for (unsigned fault=0;fault<5;++fault) {
        auto store=initial();
        DeliveryOwner<Store> owner(store);
        assert(owner.load(0));
        auto c=measured_event(1,MainsState::unknown,MainsState::present,0);
        auto plan=owner.prepare(c,9,-123,0);
        assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},0));
        MessageContext gap{};
        gap.admitted=true; gap.event_sequence=2;
        gap.event={SupplyChange::unknown,MainsState::present,MainsState::unknown,10000,true};
        auto baseline=measured_event(3,MainsState::unknown,MainsState::present,30000);
        baseline.event.change=SupplyChange::baseline; baseline.event.continuity_lost=true;
        assert(owner.prepare_rebaseline(gap,baseline,9,-123,59999).action==A::none);
        assert(store.writes==2);
        if (fault==1) store.writable=false;
        plan=owner.prepare_rebaseline(gap,baseline,9,-123,60000);
        if (fault==1) { assert(plan.action==A::reconcile && owner.locked()); continue; }
        assert(plan.action==A::persist_then_send && plan.next.acknowledged==2);
        auto reboot=store; DeliveryOwner<Store> recovery(reboot);
        assert(!recovery.load(0));
        if (fault==2) {
            assert(!owner.accept(plan.next.attempt,{RetryResult::accepted,-123,11,0},60000));
            assert(owner.locked());
            continue;
        }
        assert(owner.accept(plan.next.attempt,{RetryResult::rate_limited,0,0,120},60000));
        assert(owner.prepare_diagnostic(9,-123,180000).action==A::none);
        if (fault==3) ++baseline.event.observed_ms;
        if (fault==4) {
            auto restarted=store; DeliveryOwner<Store> new_owner(restarted);
            assert(new_owner.load(0));
            assert(new_owner.prepare_rebaseline(gap,baseline,9,-123,180000).action==A::reconcile);
            continue;
        }
        plan=owner.prepare_rebaseline(gap,baseline,9,-123,180000);
        if (fault==3) { assert(plan.action==A::reconcile && owner.locked()); continue; }
        assert(plan.action==A::persist_then_send && plan.next.pending_sequence==3);
        assert(plan.next.attempt==3 && plan.next.message_id==10);
        assert(owner.accept(plan.next.attempt,{RetryResult::accepted,-123,10,0},180000));
        DeliveryState saved{};
        assert(decode_delivery(store.bytes,saved) && saved.acknowledged==3 &&
               saved.message_id==10 && saved.pending==MessageIntent::none);
    }
}

int main() {
    test_preflight_limit();
    diagnostic_edit();
    rebaseline_retry();
    short_outage(false); short_outage(true); short_outage_rejections();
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
