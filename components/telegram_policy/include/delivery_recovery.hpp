#pragma once
#include "bot_reply.hpp"
#include "delivery_record.hpp"
#include "delivery_transaction.hpp"
#include <array>
#include <cstdio>
#include <string_view>

namespace powerwatch {
// Rules for what happens after a send that did not succeed. None of them
// locks the bot: every failure only sets a pause before the next try.
//
// - Telegram answered "no" (wrong chat, no rights, deleted message):
//   the attempt is dropped. A failed edit also forgets the message, so
//   the next post creates a new one.
// - Telegram answered "too many requests": wait as long as it asks.
// - No clear answer for an edit (timeout, cut connection, reboot during
//   the send): the attempt is dropped; repeating an edit is harmless.
// - No clear answer for a NEW message: it may already be in the channel,
//   and a repeat would post it twice. The attempt stays open until an
//   admin checks the channel and answers with its code
//   (resolve_unknown_create, create_code).

// Pause in seconds after the given number of failures in a row (1 to 3).
constexpr std::uint32_t failure_pause(std::uint8_t failures) {
    return failures <= 1 ? 60U : failures == 2 ? 300U : 1800U;
}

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
    case RetryResult::rejected: {
        const auto sequence = s.pending_sequence;
        if (!settle_delivery(s, attempt, DeliveryOutcome::proven_rejected, 0, 0))
            return false;
        if (!create && sequence) {
            // The shown message is gone: post the current state again.
            s.message_id = 0;
            s.acknowledged = sequence - 1;
        }
        detail::count_failure(s, 0);
        return true;
    }
    default:
        // Never close an unknown create here: see resolve_unknown_create.
        if (create || !settle_delivery(s, attempt, DeliveryOutcome::abandoned, 0, 0))
            return false;
        detail::count_failure(s, 0);
        return true;
    }
}

// Sequence given to an open create that was carried over from an earlier
// boot. Its state number means nothing in this boot, so /sent does not
// mark any state of this boot as posted.
constexpr std::uint64_t previous_boot_sequence = ~std::uint64_t{0};

// True when the open attempt is a new message with unknown result.
inline bool unknown_create(const DeliveryState& s) {
    return s.pending == MessageIntent::create;
}

// An edit left open by a stop or reboot is closed as "no clear answer".
// An open create is kept for the admin. False if the record is damaged.
inline bool resolve_interrupted(DeliveryState& s) {
    if (s.pending == MessageIntent::none || unknown_create(s)) return true;
    return settle_reply(s, s.attempt, BotReply{});
}

// Short code that names one open create, like "17-1a2b3c4d". The admin
// repeats it in /sent or /resend. What it guarantees:
// - The attempt number (before "-") is compared exactly. Attempt numbers
//   only grow and survive a reboot, so an answer to an earlier problem,
//   or a second admin answering after the first, never matches.
// - Bot and channel are exact by design: a command reaches only the bot
//   that polls it, and that bot's record holds one channel and one bot
//   (scope_matches). Provisioning resets the record and attempt numbers;
//   answers sent before a boot are dropped by the first getUpdates.
// - The part after "-" is a CRC-32 of bot ID, channel ID and attempt. It
//   only catches a code copied from another board's question; two
//   different destinations share it with a chance of 1 in 4 billion.
using CreateCode = std::array<char, 32>;

inline std::uint32_t create_check(const DeliveryState& s) {
    std::array<std::uint8_t, 24> bytes{};
    const std::uint64_t parts[] = {s.bot_id, static_cast<std::uint64_t>(s.chat_id), s.attempt};
    for (unsigned p = 0; p < 3; ++p)
        for (unsigned i = 0; i < 8; ++i)
            bytes[8 * p + i] = static_cast<std::uint8_t>(parts[p] >> (8 * i));
    return delivery_crc(bytes.data(), bytes.size());
}

// Writes the code of the open create. False if no create is open.
inline bool create_code(const DeliveryState& s, CreateCode& out) {
    out = {};
    if (!unknown_create(s)) return false;
    std::snprintf(out.data(), out.size(), "%llu-%08lx",
                  static_cast<unsigned long long>(s.attempt),
                  static_cast<unsigned long>(create_check(s)));
    return true;
}

inline bool create_code_matches(const DeliveryState& s, std::string_view code) {
    CreateCode own{};
    return create_code(s, own) && code == std::string_view(own.data());
}

// The admin looked at the channel after a create with unknown result.
// code must be the code of the open create (create_code); any other code
// changes nothing and returns false.
// posted=true: the message is there. Its ID is unknown, so it cannot be
// edited; the next change of state posts a new message. For a message
// from an earlier boot the current state is posted as a new message.
// posted=false: it is not there; it is sent again after a short pause.
inline bool resolve_unknown_create(DeliveryState& s, bool posted, std::string_view code) {
    if (!create_code_matches(s, code)) return false;
    const auto sequence = s.pending_sequence;
    if (!settle_delivery(s, s.attempt, DeliveryOutcome::abandoned, 0, 0)) return false;
    if (posted) {
        if (sequence != previous_boot_sequence) s.acknowledged = sequence;
        s.message_id = 0;
    }
    s.rate_failures = 0;
    s.cooldown_seconds = 60;
    return true;
}
}  // namespace powerwatch
