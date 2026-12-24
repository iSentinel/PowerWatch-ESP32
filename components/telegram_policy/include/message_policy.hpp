#pragma once
#include "outage_policy.hpp"
#include <cstdint>

namespace powerwatch {
enum class MessageIntent { none, create, edit, reconcile };
struct MessageContext {
    bool admitted = false;
    bool identity_known = false;
    bool delivery_uncertain = false;
    bool observation_fresh = false;
    MainsState current = MainsState::unknown;
    std::uint64_t previous_sequence = 0;
    std::uint64_t event_sequence = 0;
    SupplyEvent event{};
};

// Pure planning only: decide what to do with the channel message.
// One message per state: a new state (power came, went, or only some
// phases) gets a new message; later voltage changes edit it. "No power"
// is never edited. After a reboot the first state edits the last message.
constexpr MessageIntent message_intent(const MessageContext& c) {
    if (!c.admitted) return MessageIntent::none;
    if (c.delivery_uncertain) return MessageIntent::reconcile;
    if (!c.observation_fresh || c.current == MainsState::unknown)
        return MessageIntent::none;
    if (c.event_sequence < c.previous_sequence || c.event.current != c.current)
        return MessageIntent::reconcile;
    const bool absent = c.current == MainsState::absent;
    if (c.event_sequence == c.previous_sequence) {
        // Already posted. Without a known message there is nothing to edit.
        return absent || !c.identity_known ? MessageIntent::none : MessageIntent::edit;
    }
    if (c.event.change == SupplyChange::baseline && c.identity_known && !absent)
        return MessageIntent::edit;
    return MessageIntent::create;
}
}
