// Host test for the channel message rules: one message per state,
// voltage edits, "no power" never edited, gaps in the sequence allowed.
#include "message_policy.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;

namespace {
using I = MessageIntent;

MessageContext state(MainsState current, std::uint64_t sequence, MainsState previous) {
    MessageContext c{};
    c.admitted = c.observation_fresh = true;
    c.current = current;
    c.event_sequence = sequence;
    c.event = {previous == MainsState::unknown ? SupplyChange::baseline : SupplyChange::transition,
               previous, current, 100, false};
    return c;
}

void not_ready() {
    MessageContext c{};
    assert(message_intent(c) == I::none);
    c.admitted = true;
    c.delivery_uncertain = true;
    assert(message_intent(c) == I::reconcile);
    c.delivery_uncertain = false;
    assert(message_intent(c) == I::none);  // no evidence yet
    c = state(MainsState::present, 1, MainsState::unknown);
    c.observation_fresh = false;
    assert(message_intent(c) == I::none);
}

void baseline() {
    auto c = state(MainsState::present, 1, MainsState::unknown);
    assert(message_intent(c) == I::create);
    c.identity_known = true;  // after a reboot: refresh the last message
    assert(message_intent(c) == I::edit);
    c = state(MainsState::absent, 1, MainsState::unknown);
    c.identity_known = true;
    assert(message_intent(c) == I::create);  // "no power" is always new
}

void same_state() {
    auto c = state(MainsState::present, 2, MainsState::absent);
    c.previous_sequence = 2;
    c.identity_known = true;
    assert(message_intent(c) == I::edit);  // voltages changed
    c.current = c.event.current = MainsState::absent;
    assert(message_intent(c) == I::none);  // "no power" is never edited
    c.current = c.event.current = MainsState::present;
    c.identity_known = false;  // posted, but its ID is unknown (admin's /sent)
    assert(message_intent(c) == I::none);  // nothing to edit, never posted twice
}

void changes() {
    for (auto now : {MainsState::present, MainsState::partial, MainsState::absent}) {
        auto c = state(now, 3, MainsState::present);
        c.previous_sequence = 2;
        c.identity_known = true;
        assert(message_intent(c) == I::create);
        c.previous_sequence = 1;  // a change was skipped during a pause
        assert(message_intent(c) == I::create);
        c.previous_sequence = 4;  // sequence went back: program error
        assert(message_intent(c) == I::reconcile);
    }
    auto c = state(MainsState::present, 2, MainsState::absent);
    c.event.current = MainsState::partial;  // event does not match the state
    assert(message_intent(c) == I::reconcile);
}
}  // namespace

int main() {
    not_ready();
    baseline();
    same_state();
    changes();
    std::puts("Telegram message intent: PASS (state changes, edits, gaps, no delivery)");
}
