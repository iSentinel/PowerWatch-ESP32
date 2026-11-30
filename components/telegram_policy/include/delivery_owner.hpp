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

    bool load() {
        if (loaded_ || locked_) return false;
        DeliveryRecord bytes{};
        if (!store_.read(bytes) || !decode_delivery(bytes,state_) ||
            state_.pending!=MessageIntent::none) return fail();
        loaded_=true;
        return true;
    }

    DeliveryPlan prepare(MessageContext context,std::uint64_t boot,std::int64_t chat) {
        if (!loaded_ || locked_ || active_) return {DeliveryAction::reconcile,state_};
        auto plan=plan_delivery(state_,context,boot,chat);
        if (plan.action==DeliveryAction::reconcile) {
            fail();
            return plan;
        }
        if (plan.action==DeliveryAction::none) return plan;
        if (!persist(plan.next)) return {DeliveryAction::reconcile,state_};
        active_=plan.action==DeliveryAction::persist_then_send;
        return plan;
    }

    // Only accepted replies can settle in this increment. Rejection and 429
    // retain the pending record until persistent cooldown is implemented.
    bool accept(std::uint64_t attempt,const BotReply& reply) {
        if (!loaded_ || locked_ || !active_) return false;
        if (reply.outcome!=RetryResult::accepted) return fail();
        auto next=state_;
        if (!settle_delivery(next,attempt,DeliveryOutcome::accepted,
                             reply.chat,reply.message)) return fail();
        if (!persist(next)) return false;
        active_=false;
        return true;
    }
    bool locked() const { return locked_; }

private:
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
    bool loaded_=false, locked_=false, active_=false;
};
}
