#pragma once
#include "delivery_record.hpp"
#include "delivery_recovery.hpp"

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
    // An unfinished edit from the last boot is closed here (see
    // resolve_interrupted). An unfinished create is kept for the admin and
    // marked as coming from an earlier boot (see previous_boot_sequence).
    if (state.attempt==std::numeric_limits<std::uint64_t>::max() ||
        !resolve_interrupted(state)) {
        plan.result=BootRebindResult::manual_reconciliation;
        return plan;
    }
    // Boot-local sequence continuity cannot be recovered from this record.
    // Retain message identity, attempt, cooldown and rate-limit budget.
    state.boot_id=boot;
    state.acknowledged=0;
    if (unknown_create(state)) state.pending_sequence=previous_boot_sequence;
    if (encode_delivery(state,plan.next)) plan.result=BootRebindResult::ready;
    return plan;
}
}
