#pragma once
#include "bot_reply.hpp"
#include "delivery_transaction.hpp"

namespace powerwatch {
// Rules for what happens after a send that did not succeed. None of them
// locks the bot: every failure only sets a pause before the next try.
//
// - Telegram answered "no" (wrong chat, no rights, deleted message):
//   the attempt is dropped. A failed edit also forgets the message, so
//   the next post creates a new one.
// - Telegram answered "too many requests": wait as long as it asks.
// - No clear answer (timeout, cut connection, reboot during the send):
//   the attempt is dropped too. Repeating an edit is harmless. Repeating
//   a create may, rarely, post the same text twice, so it waits longer.

// Pause in seconds after the given number of failures in a row (1 to 3).
constexpr std::uint32_t failure_pause(std::uint8_t failures) {
    return failures <= 1 ? 60U : failures == 2 ? 300U : 1800U;
}
// Extra wait before a create whose earlier result is unknown.
constexpr std::uint32_t uncertain_create_pause = 300;

namespace detail {
inline void count_failure(DeliveryState& s, std::uint32_t at_least) {
    if (s.rate_failures < 3) ++s.rate_failures;
    const auto pause = failure_pause(s.rate_failures);
    s.cooldown_seconds = pause > at_least ? pause : at_least;
}
}  // namespace detail

// Close the pending attempt with Telegram's reply. False only when the
// reply does not belong to the attempt (a program error, not a network one).
inline bool settle_reply(DeliveryState& s, std::uint64_t attempt, const BotReply& reply) {
    const bool create = s.pending == MessageIntent::create;
    switch (reply.outcome) {
    case RetryResult::accepted:
    case RetryResult::unchanged: {
        const bool same = reply.outcome == RetryResult::unchanged;
        if (same && create) return false;
        if (!settle_delivery(s, attempt, DeliveryOutcome::accepted,
                             same ? s.chat_id : reply.chat,
                             same ? s.message_id : reply.message)) return false;
        s.rate_failures = 0;
        s.cooldown_seconds = 60;
        return true;
    }
    case RetryResult::rate_limited:
        if (!reply.retry_seconds || reply.retry_seconds > 86400 ||
            !settle_delivery(s, attempt, DeliveryOutcome::proven_rejected, 0, 0))
            return false;
        detail::count_failure(s, static_cast<std::uint32_t>(reply.retry_seconds));
        return true;
    case RetryResult::rejected:
        if (!settle_delivery(s, attempt, DeliveryOutcome::proven_rejected, 0, 0))
            return false;
        if (!create) s.message_id = 0;
        detail::count_failure(s, 0);
        return true;
    default:
        if (!settle_delivery(s, attempt, DeliveryOutcome::abandoned, 0, 0)) return false;
        detail::count_failure(s, create ? uncertain_create_pause : 0);
        return true;
    }
}

// A record that still holds an unfinished send (the board stopped during
// it) is closed as "no clear answer". False if the record is damaged.
inline bool resolve_interrupted(DeliveryState& s) {
    if (s.pending == MessageIntent::none) return true;
    return settle_reply(s, s.attempt, BotReply{});
}
}  // namespace powerwatch
