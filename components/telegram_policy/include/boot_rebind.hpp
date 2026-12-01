#pragma once
#include "delivery_record.hpp"

namespace powerwatch {
enum class BootRebindResult { denied, ready, manual_reconciliation };
struct BootRebindPlan {
    BootRebindResult result=BootRebindResult::denied;
    DeliveryRecord next{};
};

// Pure proposal, no write or network. Approval must refer to the exact
// reviewed record and new boot scope, with one exclusive store owner.
inline BootRebindPlan plan_boot_rebind(const DeliveryRecord& current,
    const DeliveryRecord& reviewed,std::uint64_t boot,std::int64_t chat,
    std::uint64_t bot,bool approved) {
    BootRebindPlan plan{};
    if (!approved || current!=reviewed || !boot) return plan;
    DeliveryState state{};
    if (!decode_delivery(current,state) || state.chat_id!=chat ||
        state.bot_id!=bot || state.boot_id==boot) return plan;
    if (state.pending!=MessageIntent::none || state.rate_failures>=3 ||
        state.attempt==std::numeric_limits<std::uint64_t>::max()) {
        plan.result=BootRebindResult::manual_reconciliation;
        return plan;
    }
    // Boot-local sequence continuity cannot be recovered from this record.
    // Retain message identity, attempt, cooldown and rate-limit budget.
    state.boot_id=boot;
    state.acknowledged=0;
    if (encode_delivery(state,plan.next)) plan.result=BootRebindResult::ready;
    return plan;
}
}
