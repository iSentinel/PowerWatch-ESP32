#include "delivery_transaction.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
void measured_text_guards() {
    using A=DeliveryAction;
    using I=MessageIntent;
    DeliveryState state{};
    state.initialized=true; state.bot_id=1; state.chat_id=-123; state.boot_id=1;
    MessageContext c{};
    c.admitted=true; c.observation_fresh=true; c.publish_nonpresent=true;
    c.current=MainsState::absent; c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::absent,100,false};
    auto plan=plan_delivery(state,c,1,-123);
    assert(plan.action==A::persist_then_send && plan.next.pending==I::create);
    auto pending=plan.next;
    assert(plan_delivery(pending,c,1,-123).action==A::reconcile);
    assert(settle_delivery(pending,1,DeliveryOutcome::accepted,-123,10));
    state=pending;
    c.current=MainsState::partial; c.event_sequence=2;
    c.event={SupplyChange::transition,MainsState::absent,MainsState::partial,200,false};
    plan=plan_delivery(state,c,1,-123);
    assert(plan.action==A::persist_then_send && plan.next.pending==I::edit);
    assert(plan.next.message_id==10 && plan.next.pending_sequence==2);
    assert(!settle_delivery(plan.next,2,DeliveryOutcome::accepted,-123,11));
    auto media=state; media.kind=DeliveryKind::photo;
    assert(plan_delivery(media,c,1,-123).action==A::reconcile);
    auto missing=state; missing.message_id=0;
    assert(plan_delivery(missing,c,1,-123).action==A::reconcile);
    c.event.continuity_lost=true;
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    c.event.continuity_lost=false; c.event_sequence=3;
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    c.event_sequence=2; c.observation_fresh=false;
    assert(plan_delivery(state,c,1,-123).action==A::none);
    c.observation_fresh=true; c.current=MainsState::unknown;
    assert(plan_delivery(state,c,1,-123).action==A::none);
    c.current=MainsState::partial; c.publish_nonpresent=false;
    assert(plan_delivery(media,c,1,-123).action==A::persist_ack);
}

int main() {
    measured_text_guards();
    using A=DeliveryAction;
    DeliveryState state{};
    MessageContext c{};
    c.admitted=true;
    c.observation_fresh=true;
    c.current=MainsState::present;
    c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    state.initialized=true; state.bot_id=1; state.chat_id=-123; state.boot_id=1;
    assert(plan_delivery(state,c,2,-123).action==A::reconcile);
    assert(plan_delivery(state,c,1,-124).action==A::reconcile);
    auto p=plan_delivery(state,c,1,-123);
    assert(p.action==A::persist_then_send);
    assert(p.next.pending==MessageIntent::create && p.next.attempt==1);
    assert(state.pending==MessageIntent::none);
    state=p.next; // simulate acknowledged atomic persistence
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    assert(!settle_delivery(state,1,DeliveryOutcome::uncertain,0,0));
    assert(!settle_delivery(state,2,DeliveryOutcome::accepted,-123,10));
    assert(!settle_delivery(state,1,DeliveryOutcome::accepted,-124,10));
    assert(!settle_delivery(state,1,DeliveryOutcome::accepted,-123,0));
    assert(settle_delivery(state,1,DeliveryOutcome::accepted,-123,10));
    assert(state.message_id==10 && state.acknowledged==1);
    p=plan_delivery(state,c,1,-123);
    assert(p.next.pending==MessageIntent::edit && p.next.attempt==2);
    state=p.next;
    assert(!settle_delivery(state,2,DeliveryOutcome::accepted,-123,11));
    assert(settle_delivery(state,2,DeliveryOutcome::proven_rejected,0,0));
    assert(state.message_id==10 && state.acknowledged==1);
    c.current=MainsState::absent; c.event_sequence=2;
    c.event={SupplyChange::transition,MainsState::present,MainsState::absent,200,false};
    p=plan_delivery(state,c,1,-123);
    assert(p.action==A::persist_ack && p.next.acknowledged==2);
    state=p.next;
    c.current=MainsState::present; c.event_sequence=3;
    c.event={SupplyChange::transition,MainsState::absent,MainsState::present,300,false};
    p=plan_delivery(state,c,1,-123);
    assert(p.next.pending==MessageIntent::create);
    state=p.next;
    assert(!settle_delivery(state,3,DeliveryOutcome::accepted,-123,10));
    assert(settle_delivery(state,3,DeliveryOutcome::accepted,-123,11));
    assert(state.message_id==11 && state.acknowledged==3);
    c.event_sequence=5;
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    c.event_sequence=3; c.observation_fresh=false;
    assert(plan_delivery(state,c,1,-123).action==A::none);
    c.observation_fresh=true;
    state.attempt=std::numeric_limits<std::uint64_t>::max();
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    std::puts("Telegram delivery transaction: PASS (legacy and measured text guards)");
}
