#pragma once
#include "delivery_transaction.hpp"
#include "delivery_retry.hpp"
#include <string_view>

namespace powerwatch {
struct BotReply {
    RetryResult outcome = RetryResult::uncertain;
    std::int64_t chat = 0, message = 0;
    std::uint64_t retry_seconds = 0;
};
// Caller must establish authenticated TLS, complete response and cleanup.
BotReply decode_bot_reply(std::string_view body, int status,
                          bool authenticated_complete, const DeliveryState& pending);
}
