#include "message_policy.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;

int main() {
    using I = MessageIntent;
    MessageContext c{};
    assert(message_intent(c)==I::none);
    c.admitted=true;
    c.delivery_uncertain=true;
    assert(message_intent(c)==I::reconcile);
    c.delivery_uncertain=false;
    c.observation_fresh=true;
    assert(message_intent(c)==I::none);
    c.current=MainsState::present;
    assert(message_intent(c)==I::none);
    c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    assert(message_intent(c)==I::create);
    c.identity_known=true;
    assert(message_intent(c)==I::edit);
    c.previous_sequence=1;
    assert(message_intent(c)==I::edit);
    c.observation_fresh=false;
    assert(message_intent(c)==I::none);
    c.observation_fresh=true;
    c.current=MainsState::absent;
    assert(message_intent(c)==I::none);
    c.current=MainsState::present;
    c.event_sequence=2;
    c.event={SupplyChange::transition,MainsState::absent,MainsState::present,200,false};
    assert(message_intent(c)==I::create);
    c.event.previous=MainsState::partial;
    assert(message_intent(c)==I::edit);
    c.identity_known=false;
    assert(message_intent(c)==I::reconcile);
    c.identity_known=true;
    c.event.continuity_lost=true;
    assert(message_intent(c)==I::reconcile);
    c.event.continuity_lost=false;
    c.event_sequence=3;
    assert(message_intent(c)==I::reconcile);
    c.event_sequence=0;
    assert(message_intent(c)==I::reconcile);
    c.event_sequence=2;
    c.event.current=MainsState::partial;
    assert(message_intent(c)==I::reconcile);
    c.event.current=MainsState::present;
    c.event.previous=MainsState::unknown;
    assert(message_intent(c)==I::reconcile);
    c.event.change=SupplyChange::unknown;
    assert(message_intent(c)==I::reconcile);
    std::puts("Telegram message intent: PASS (18 assertions, no delivery)");
}
