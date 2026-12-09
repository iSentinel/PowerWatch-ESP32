#pragma once
#include "message_policy.hpp"
#include "bot_identity.hpp"
#include <limits>

namespace powerwatch {
// Logical state only. Storage must atomically persist the entire record.
// IDs are scoped to a configured chat and boot session; no implicit reset.
enum class DeliveryKind : std::uint8_t { text=0, photo=1 };
struct DeliveryState {
    std::int64_t chat_id = 0;
    std::int64_t message_id = 0;
    std::uint64_t boot_id = 0, acknowledged = 0, attempt = 0;
    std::uint64_t pending_sequence = 0;
    MessageIntent pending = MessageIntent::none;
    bool initialized = false;
    std::uint64_t bot_id = 0;
    std::uint32_t cooldown_seconds = 0;
    std::uint8_t rate_failures = 0;
    DeliveryKind kind=DeliveryKind::text;
};

enum class DeliveryAction { none, persist_ack, persist_then_send, reconcile };
struct DeliveryPlan {
    DeliveryAction action = DeliveryAction::none;
    DeliveryState next{};
};

constexpr bool delivery_valid(const DeliveryState& s) {
    if (!s.initialized || !s.chat_id || !s.boot_id || s.message_id < 0 ||
        !s.bot_id || s.bot_id>bot_id_max ||
        (s.kind!=DeliveryKind::text && s.kind!=DeliveryKind::photo))
        return false;
    if (s.rate_failures>3 || (s.rate_failures && s.cooldown_seconds<60) ||
        (s.cooldown_seconds && s.cooldown_seconds<60)) return false;
    if (s.pending == MessageIntent::none) return s.pending_sequence == 0;
    return (s.pending == MessageIntent::create || s.pending == MessageIntent::edit) &&
           s.attempt != 0 && s.pending_sequence != 0 &&
           s.pending_sequence >= s.acknowledged &&
           s.pending_sequence - s.acknowledged <= 1 &&
           (s.pending != MessageIntent::edit || s.message_id > 0);
}

inline DeliveryPlan plan_delivery(const DeliveryState& s, MessageContext context,
                                  std::uint64_t boot_id, std::int64_t chat_id) {
    DeliveryPlan plan{DeliveryAction::none,s};
    if (!context.admitted) return plan;
    if (!delivery_valid(s) || s.boot_id != boot_id || s.chat_id != chat_id ||
        s.pending != MessageIntent::none || context.delivery_uncertain ||
        context.event_sequence < s.acknowledged ||
        context.event_sequence - s.acknowledged > 1) {
        plan.action=DeliveryAction::reconcile;
        return plan;
    }
    if (context.event_sequence == 0) return plan;
    // The media path retains acknowledgement-only nonpresent events.
    if (s.kind == DeliveryKind::photo && context.publish_nonpresent) {
        plan.action=DeliveryAction::reconcile;
        return plan;
    }
    if (!context.publish_nonpresent && context.current != MainsState::present && context.observation_fresh &&
        context.event_sequence > s.acknowledged &&
        context.event.current == context.current &&
        (context.event.change == SupplyChange::baseline ||
         context.event.change == SupplyChange::transition) &&
        !context.event.continuity_lost) {
        plan.next.acknowledged=context.event_sequence;
        plan.action=DeliveryAction::persist_ack;
        return plan;
    }
    context.previous_sequence=s.acknowledged;
    context.identity_known=s.message_id>0;
    const auto intent=message_intent(context);
    if (intent==MessageIntent::reconcile ||
        (intent!=MessageIntent::none &&
         s.attempt==std::numeric_limits<std::uint64_t>::max())) {
        plan.action=DeliveryAction::reconcile;
    } else if (intent==MessageIntent::create || intent==MessageIntent::edit) {
        plan.next.pending=intent;
        plan.next.pending_sequence=context.event_sequence;
        ++plan.next.attempt;
        plan.action=DeliveryAction::persist_then_send;
    }
    return plan;
}

// Diagnostic edit is not a measured power event. Preserve the acknowledged
// sequence and bind the operation to the existing text message only.
inline DeliveryPlan plan_diagnostic_edit(const DeliveryState& s,
                                         std::uint64_t boot,std::int64_t chat) {
    DeliveryPlan plan{DeliveryAction::none,s};
    if (!delivery_valid(s) || s.boot_id!=boot || s.chat_id!=chat ||
        s.kind!=DeliveryKind::text || s.pending!=MessageIntent::none ||
        s.rate_failures>=3) {
        plan.action=DeliveryAction::reconcile;
        return plan;
    }
    if (!s.message_id || !s.acknowledged) return plan;
    if (s.attempt==std::numeric_limits<std::uint64_t>::max()) {
        plan.action=DeliveryAction::reconcile;
        return plan;
    }
    plan.next.pending=MessageIntent::edit;
    plan.next.pending_sequence=s.acknowledged;
    ++plan.next.attempt;
    plan.action=DeliveryAction::persist_then_send;
    return plan;
}

// Consume an observed, superseded text transition, not a Telegram receipt.
// A gap without both consecutive observed transitions is never eligible.
constexpr bool can_consume_deferred(const DeliveryState& s,
                                    const MessageContext& old,
                                    const MessageContext& next,
                                    std::uint64_t now) {
    if (!delivery_valid(s) || s.kind!=DeliveryKind::text ||
        s.pending!=MessageIntent::none || s.message_id<=0 ||
        !old.admitted || !next.admitted || !old.publish_nonpresent ||
        !next.publish_nonpresent || !old.observation_fresh ||
        !next.observation_fresh || old.delivery_uncertain ||
        next.delivery_uncertain || old.event.continuity_lost ||
        next.event.continuity_lost) return false;
    if (old.event_sequence<=s.acknowledged ||
        old.event_sequence-s.acknowledged!=1 ||
        next.event_sequence<=old.event_sequence ||
        next.event_sequence-old.event_sequence!=1) return false;
    if (old.event.change!=SupplyChange::transition ||
        next.event.change!=SupplyChange::transition ||
        old.event.current!=old.current || next.event.current!=next.current ||
        old.event.previous==MainsState::unknown || old.event.previous==old.current ||
        next.event.previous!=old.current || next.current==old.current ||
        old.current==MainsState::unknown || next.current==MainsState::unknown)
        return false;
    return old.event.observed_ms<next.event.observed_ms &&
           next.event.observed_ms<=now;
}

constexpr bool same_observed_event(const MessageContext& a,const MessageContext& b) {
    return a.event_sequence==b.event_sequence && a.current==b.current &&
        a.event.change==b.event.change && a.event.previous==b.event.previous &&
        a.event.current==b.event.current && a.event.observed_ms==b.event.observed_ms &&
        a.event.continuity_lost==b.event.continuity_lost;
}

// Explicitly witnessed measurement loss followed by a fresh, confirmed
// baseline. The unknown event is consumed, not represented as delivery.
// This pure proposal does not authorize a transport or NVS write.
inline DeliveryPlan plan_observed_rebaseline(const DeliveryState& s,
    const MessageContext& gap,const MessageContext& baseline,
    std::uint64_t boot,std::int64_t chat,std::uint64_t now) {
    DeliveryPlan plan{DeliveryAction::reconcile,s};
    if (!delivery_valid(s) || s.kind!=DeliveryKind::text ||
        s.boot_id!=boot || s.chat_id!=chat || s.pending!=MessageIntent::none ||
        s.message_id<=0 || !s.acknowledged || s.rate_failures>=3 ||
        s.attempt==std::numeric_limits<std::uint64_t>::max()) return plan;
    if (!gap.admitted || !baseline.admitted || gap.delivery_uncertain ||
        baseline.delivery_uncertain || gap.observation_fresh ||
        !baseline.observation_fresh || !baseline.publish_nonpresent)
        return plan;
    if (gap.event_sequence<=s.acknowledged ||
        gap.event_sequence-s.acknowledged!=1 ||
        baseline.event_sequence<=gap.event_sequence ||
        baseline.event_sequence-gap.event_sequence!=1) return plan;
    if (gap.current!=MainsState::unknown ||
        gap.event.change!=SupplyChange::unknown ||
        gap.event.current!=MainsState::unknown ||
        gap.event.previous==MainsState::unknown || !gap.event.continuity_lost ||
        baseline.event.change!=SupplyChange::baseline ||
        baseline.event.previous!=MainsState::unknown ||
        baseline.current==MainsState::unknown ||
        baseline.event.current!=baseline.current ||
        !baseline.event.continuity_lost ||
        gap.event.observed_ms>=baseline.event.observed_ms ||
        baseline.event.observed_ms>now) return plan;
    plan.next.acknowledged=gap.event_sequence;
    plan.next.pending_sequence=baseline.event_sequence;
    plan.next.pending=MessageIntent::edit;
    ++plan.next.attempt;
    plan.action=DeliveryAction::persist_then_send;
    return plan;
}

enum class DeliveryOutcome { accepted, proven_rejected, uncertain };

// Only a verified reply from the owned attempt can clear pending.
// False leaves the original pending record unchanged for reconciliation.
inline bool settle_delivery(DeliveryState& s, std::uint64_t attempt,
                            DeliveryOutcome outcome, std::int64_t reply_chat,
                            std::int64_t reply_message) {
    if (!delivery_valid(s) || s.pending==MessageIntent::none ||
        attempt!=s.attempt || outcome==DeliveryOutcome::uncertain) return false;
    if (outcome==DeliveryOutcome::accepted) {
        if (reply_chat!=s.chat_id || reply_message<=0 ||
            (s.pending==MessageIntent::edit && reply_message!=s.message_id) ||
            (s.pending==MessageIntent::create && reply_message<=s.message_id))
            return false;
        s.message_id=reply_message;
        s.acknowledged=s.pending_sequence;
    } else if (outcome!=DeliveryOutcome::proven_rejected) return false;
    s.pending=MessageIntent::none;
    s.pending_sequence=0;
    return true;
}
}
