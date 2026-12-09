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
    bool publish_nonpresent = false; // Explicit text status, not media.
};

// Pure planning only. Caller must persist acknowledgement and sequence;
// no network, retry, message identity storage, or credential handling here.
constexpr MessageIntent message_intent(const MessageContext& c) {
    if (!c.admitted) return MessageIntent::none;
    if (c.delivery_uncertain) return MessageIntent::reconcile;
    if (!c.observation_fresh ||
        (c.current != MainsState::present &&
         (!c.publish_nonpresent || (c.current != MainsState::partial &&
                                    c.current != MainsState::absent))))
        return MessageIntent::none;
    if (c.event_sequence < c.previous_sequence) return MessageIntent::reconcile;
    if (c.event_sequence == c.previous_sequence)
        return c.identity_known ? MessageIntent::edit : MessageIntent::none;
    if (c.event_sequence - c.previous_sequence != 1)
        return MessageIntent::reconcile;
    if (c.event.current != c.current || c.event.continuity_lost)
        return MessageIntent::reconcile;
    switch (c.event.change) {
    case SupplyChange::baseline:
        if (c.event.previous != MainsState::unknown)
            return MessageIntent::reconcile;
        return c.identity_known ? MessageIntent::edit : MessageIntent::create;
    case SupplyChange::transition:
        if (c.current != MainsState::present) {
            if (c.event.previous == MainsState::unknown ||
                c.event.previous == c.current) return MessageIntent::reconcile;
            return c.identity_known ? MessageIntent::edit : MessageIntent::reconcile;
        }
        if (c.event.previous == MainsState::absent)
            return MessageIntent::create;
        if (c.event.previous == MainsState::partial)
            return c.identity_known ? MessageIntent::edit : MessageIntent::reconcile;
        return MessageIntent::reconcile;
    default:
        return MessageIntent::reconcile;
    }
}
}
