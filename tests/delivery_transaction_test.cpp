#include "delivery_transaction.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
int main() {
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
    // Power went off: a new "no power" message.
    c.current=MainsState::absent; c.event_sequence=2;
    c.event={SupplyChange::transition,MainsState::present,MainsState::absent,200,false};
    p=plan_delivery(state,c,1,-123);
    assert(p.action==A::persist_then_send && p.next.pending==MessageIntent::create);
    state=p.next;
    assert(settle_delivery(state,3,DeliveryOutcome::accepted,-123,11));
    assert(state.message_id==11 && state.acknowledged==2);
    // Back on: another new message.
    c.current=MainsState::present; c.event_sequence=3;
    c.event={SupplyChange::transition,MainsState::absent,MainsState::present,300,false};
    p=plan_delivery(state,c,1,-123);
    assert(p.next.pending==MessageIntent::create);
    state=p.next;
    assert(!settle_delivery(state,4,DeliveryOutcome::accepted,-123,11));
    assert(settle_delivery(state,4,DeliveryOutcome::accepted,-123,12));
    assert(state.message_id==12 && state.acknowledged==3);
    // A skipped change is fine; going back is not.
    c.event_sequence=5;
    assert(plan_delivery(state,c,1,-123).action==A::persist_then_send);
    c.event_sequence=2;
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    // An abandoned attempt clears pending without acknowledgement.
    c.event_sequence=5;
    auto abandoned=plan_delivery(state,c,1,-123).next;
    assert(settle_delivery(abandoned,abandoned.attempt,DeliveryOutcome::abandoned,0,0));
    assert(abandoned.pending==MessageIntent::none && abandoned.acknowledged==3);
    c.event_sequence=3; c.observation_fresh=false;
    assert(plan_delivery(state,c,1,-123).action==A::none);
    c.observation_fresh=true;
    state.attempt=std::numeric_limits<std::uint64_t>::max();
    assert(plan_delivery(state,c,1,-123).action==A::reconcile);
    std::puts("Telegram delivery transaction: PASS (create, edit, outage, gaps, abandoned)");
}
