#pragma once
#include "delivery_record.hpp"
#include "bot_reply.hpp"
#include "delivery_recovery.hpp"

namespace powerwatch {
// Store contract: exclusive ownership, read exact blob, write atomically
// and commit before returning true. Host model; not a physical NVS driver.
template<class Store>
class DeliveryOwner {
public:
    explicit DeliveryOwner(Store& store) : store_(store) {}
    DeliveryOwner(const DeliveryOwner&) = delete;
    DeliveryOwner& operator=(const DeliveryOwner&) = delete;

    // Read the record. An unfinished edit left by a stop or reboot is
    // closed first (see resolve_interrupted). An unfinished create waits
    // for the admin (waiting_for_admin).
    bool load(std::uint64_t now) {
        if (loaded_ || locked_) return false;
        DeliveryRecord bytes{};
        if (!store_.read(bytes) || !decode_delivery(bytes,state_)) return fail();
        if (unknown_create(state_)) unknown_=true;
        else if (state_.pending!=MessageIntent::none) {
            auto next=state_;
            if (!resolve_interrupted(next) || !persist(next)) return fail();
        }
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

    // Telegram asked to slow down during the startup check.
    bool preflight_rate_limit(std::uint64_t seconds,std::uint64_t now) {
        if (!loaded_ || locked_ || active_ || !advance(now) || now<due_ ||
            !seconds || seconds>86400) return fail();
        auto next=state_;
        detail::count_failure(next,static_cast<std::uint32_t>(seconds));
        return delay(now,next.cooldown_seconds) && persist(next);
    }

    DeliveryPlan prepare(MessageContext context,std::uint64_t boot,std::int64_t chat,std::uint64_t now) {
        if (!loaded_ || locked_ || active_ || !advance(now)) return {DeliveryAction::reconcile,state_};
        if (unknown_) return {DeliveryAction::none,state_};  // waiting for the admin
        auto plan=plan_delivery(state_,context,boot,chat);
        if (plan.action==DeliveryAction::reconcile) {
            fail();
            return plan;
        }
        if (plan.action==DeliveryAction::none) return plan;
        if (plan.action==DeliveryAction::persist_then_send && now<due_)
            return {DeliveryAction::none,state_};
        if (!persist(plan.next)) return {DeliveryAction::reconcile,state_};
        active_=plan.action==DeliveryAction::persist_then_send;
        return plan;
    }

    // Close the active attempt with Telegram's reply and store the pause
    // before the next one (see settle_reply). Never locks on a bad reply.
    bool accept(std::uint64_t attempt,const BotReply& reply,std::uint64_t now) {
        if (!loaded_ || locked_ || !active_ || !advance(now)) return false;
        const bool verified=reply.outcome!=RetryResult::uncertain;
        if (!verified && unknown_create(state_) && attempt==state_.attempt) {
            active_=false;  // keep the open create in NVS for the admin
            unknown_=true;
            return true;
        }
        auto next=state_;
        if (!settle_reply(next,attempt,reply)) return fail();
        if (!delay(now,next.cooldown_seconds) || !persist(next)) return false;
        active_=false;
        return true;
    }
    bool locked() const { return locked_; }
    // A new message may or may not be in the channel; nothing is sent
    // until the admin answers (resolve_create).
    bool waiting_for_admin() const { return unknown_; }

    // Code of the open create that the admin must repeat (create_code).
    bool create_code(CreateCode& out) const {
        return unknown_ && powerwatch::create_code(state_,out);
    }

    // The admin's answer: posted=true "it is in the channel",
    // false "send it again". A wrong or old code changes nothing.
    bool resolve_create(bool posted,std::string_view code,std::uint64_t now) {
        if (!loaded_ || locked_ || !unknown_ || !create_code_matches(state_,code) ||
            !advance(now)) return false;
        auto next=state_;
        if (!resolve_unknown_create(next,posted,code)) return fail();
        if (!delay(now,next.cooldown_seconds) || !persist(next)) return false;
        unknown_=false;
        return true;
    }

private:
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
    std::uint64_t last_=0, due_=0;
    bool loaded_=false, locked_=false, active_=false, unknown_=false;
};
}
