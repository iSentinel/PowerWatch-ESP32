#pragma once
#include "delivery_record.hpp"
#include "bot_reply.hpp"

namespace powerwatch {
// Store contract: exclusive ownership, read exact blob, write atomically
// and commit before returning true. Host model; not a physical NVS driver.
template<class Store>
class DeliveryOwner {
public:
    explicit DeliveryOwner(Store& store) : store_(store) {}
    DeliveryOwner(const DeliveryOwner&) = delete;
    DeliveryOwner& operator=(const DeliveryOwner&) = delete;

    bool load(std::uint64_t now) {
        if (loaded_ || locked_) return false;
        DeliveryRecord bytes{};
        if (!store_.read(bytes) || !decode_delivery(bytes,state_) ||
            state_.pending!=MessageIntent::none || state_.rate_failures>=3) return fail();
        if (!advance(now) || !delay(now,state_.cooldown_seconds)) return fail();
        loaded_=true;
        return true;
    }

    bool scope_matches(std::uint64_t boot,std::int64_t chat,std::uint64_t bot,
                       DeliveryKind kind=DeliveryKind::text) const {
        return loaded_ && !locked_ && state_.boot_id==boot &&
               state_.chat_id==chat && state_.bot_id==bot && state_.kind==kind;
    }

    // Read-only startup requests share the persisted delivery cooldown.
    bool preflight_ready(std::uint64_t now) {
        return loaded_ && !locked_ && !active_ && advance(now) && now>=due_;
    }

    bool preflight_rate_limit(std::uint64_t seconds,std::uint64_t now) {
        if (!loaded_ || locked_ || active_ || !advance(now) || now<due_ ||
            !seconds || seconds>std::numeric_limits<std::uint32_t>::max())
            return fail();
        auto next=state_;
        next.cooldown_seconds=static_cast<std::uint32_t>(seconds>60?seconds:60);
        ++next.rate_failures;
        if (!delay(now,next.cooldown_seconds) || !persist(next)) return false;
        if (next.rate_failures>=3) locked_=true;
        return true;
    }

    DeliveryPlan prepare(MessageContext context,std::uint64_t boot,std::int64_t chat,std::uint64_t now) {
        if (!loaded_ || locked_ || active_ || !advance(now)) return {DeliveryAction::reconcile,state_};
        if (rebaseline_.admitted || conflicting_deferred(context)) {
            fail();
            return {DeliveryAction::reconcile,state_};
        }
        auto effective=state_;
        const bool superseded=state_.boot_id==boot && state_.chat_id==chat &&
            can_consume_deferred(state_,deferred_,context,now);
        if (superseded) effective.acknowledged=deferred_.event_sequence;
        auto plan=plan_delivery(effective,context,boot,chat);
        if (plan.action==DeliveryAction::reconcile ||
            (superseded && plan.action!=DeliveryAction::persist_then_send)) {
            fail();
            return {DeliveryAction::reconcile,state_};
        }
        if (plan.action==DeliveryAction::none) return plan;
        if (plan.action==DeliveryAction::persist_then_send && now<due_) {
            if (superseded && !persist(effective))
                return {DeliveryAction::reconcile,state_};
            remember_deferred(context,now);
            return {DeliveryAction::none,state_};
        }
        if (!persist(plan.next)) return {DeliveryAction::reconcile,state_};
        deferred_={};
        active_=plan.action==DeliveryAction::persist_then_send;
        return plan;
    }

    DeliveryPlan prepare_rebaseline(const MessageContext& gap,
                                    const MessageContext& baseline,
                                    std::uint64_t boot,std::int64_t chat,std::uint64_t now) {
        if (!loaded_ || locked_ || active_ || !advance(now) || deferred_.admitted)
            return reject_plan();
        auto prior=state_;
        if (rebaseline_.admitted) {
            // Only an authenticated 429 leaves the exact in-memory proposal
            // eligible for another attempt. Never persist a sequence rewind.
            if (!state_.rate_failures || state_.acknowledged!=gap.event_sequence ||
                !same_observed_event(rebaseline_,baseline) ||
                !same_observed_event(rebaseline_gap_,gap) || gap.event_sequence<=1)
                return reject_plan();
            prior.acknowledged=gap.event_sequence-1;
        }
        const auto plan=plan_observed_rebaseline(prior,gap,baseline,boot,chat,now);
        if (plan.action!=DeliveryAction::persist_then_send) return reject_plan();
        if (now<due_) return {DeliveryAction::none,state_};
        if (!persist(plan.next)) return {DeliveryAction::reconcile,state_};
        rebaseline_=baseline;
        rebaseline_gap_=gap;
        active_=true;
        return plan;
    }

    DeliveryPlan prepare_diagnostic(std::uint64_t boot,std::int64_t chat,
                                    std::uint64_t now) {
        if (!loaded_ || locked_ || active_ || !advance(now)) {
            fail();
            return {DeliveryAction::reconcile,state_};
        }
        const auto plan=plan_diagnostic_edit(state_,boot,chat);
        if (plan.action==DeliveryAction::reconcile) {
            fail();
            return plan;
        }
        // Do not displace an already observed, deferred power transition.
        if (plan.action==DeliveryAction::none || now<due_ || deferred_.admitted || rebaseline_.admitted)
            return {DeliveryAction::none,state_};
        if (!persist(plan.next)) return {DeliveryAction::reconcile,state_};
        active_=true;
        return plan;
    }

    // A verified 429 is settled together with its durable cooldown.
    bool accept(std::uint64_t attempt,const BotReply& reply,std::uint64_t now) {
        if (!loaded_ || locked_ || !active_ || !advance(now)) return false;
        auto next=state_;
        if (reply.outcome==RetryResult::accepted) {
            if (!settle_delivery(next,attempt,DeliveryOutcome::accepted,
                                 reply.chat,reply.message)) return fail();
            next.rate_failures=0;
            next.cooldown_seconds=60;
        } else if (reply.outcome==RetryResult::rate_limited) {
            if (!reply.retry_seconds ||
                reply.retry_seconds>std::numeric_limits<std::uint32_t>::max() ||
                !settle_delivery(next,attempt,DeliveryOutcome::proven_rejected,0,0))
                return fail();
            next.cooldown_seconds=static_cast<std::uint32_t>(
                reply.retry_seconds>60?reply.retry_seconds:60);
            ++next.rate_failures;
        } else return fail();
        if (!delay(now,next.cooldown_seconds) || !persist(next)) return false;
        active_=false;
        if (reply.outcome==RetryResult::accepted) {
            rebaseline_={}; rebaseline_gap_={};
        }
        if (next.rate_failures>=3) locked_=true;
        return true;
    }
    bool locked() const { return locked_; }

private:
    DeliveryPlan reject_plan() {
        fail(); return {DeliveryAction::reconcile,state_};
    }
    bool conflicting_deferred(const MessageContext& c) const {
        return deferred_.admitted && c.admitted &&
            deferred_.event_sequence==c.event_sequence &&
            (deferred_.event.observed_ms!=c.event.observed_ms ||
             deferred_.event.previous!=c.event.previous ||
             deferred_.current!=c.current ||
             deferred_.event.current!=c.event.current ||
             deferred_.event.change!=c.event.change ||
             c.event.continuity_lost);
    }
    void remember_deferred(const MessageContext& c,std::uint64_t now) {
        if (state_.kind==DeliveryKind::text && state_.message_id>0 &&
            c.publish_nonpresent && c.admitted && c.observation_fresh &&
            !c.delivery_uncertain && !c.event.continuity_lost &&
            c.event.change==SupplyChange::transition &&
            c.event.observed_ms<=now && c.event.current==c.current &&
            c.event_sequence>state_.acknowledged &&
            c.event_sequence-state_.acknowledged==1) deferred_=c;
    }
    bool advance(std::uint64_t now) {
        if (now<last_) return fail();
        last_=now;
        return true;
    }
    bool delay(std::uint64_t now,std::uint32_t seconds) {
        const auto ms=std::uint64_t{seconds}*1000;
        if (ms>std::numeric_limits<std::uint64_t>::max()-now) return fail();
        due_=now+ms;
        return true;
    }
    bool fail() { locked_=true; return false; }
    bool persist(const DeliveryState& next) {
        DeliveryRecord bytes{}, check{};
        if (!encode_delivery(next,bytes) || !store_.write(bytes) ||
            !store_.read(check) || check!=bytes) return fail();
        state_=next;
        return true;
    }
    Store& store_;
    DeliveryState state_{};
    MessageContext deferred_{},rebaseline_{},rebaseline_gap_{};
    std::uint64_t last_=0, due_=0;
    bool loaded_=false, locked_=false, active_=false;
};
}
