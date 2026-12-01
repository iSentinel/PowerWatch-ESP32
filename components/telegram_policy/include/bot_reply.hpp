#pragma once
#include "delivery_transaction.hpp"
#include "delivery_retry.hpp"
#include <string_view>

namespace powerwatch {
// True only for a complete authenticated response to the exact getMe
// request made with the configured token. Does not prove channel rights.
bool verify_bot_identity(std::string_view body,int status,
                         bool authenticated_complete,std::uint64_t expected);

// Caller binds the authenticated response to getChatMember(chat, expected).
// Conservative channel policy: require administrator, post and edit rights.
bool verify_channel_member(std::string_view body,int status,
                           bool authenticated_complete,std::uint64_t expected);

// Read-only request rejection; zero means not a qualified 429.
std::uint64_t preflight_retry_after(std::string_view body,int status,
                                    bool authenticated_complete);

struct BotReply {
    RetryResult outcome = RetryResult::uncertain;
    std::int64_t chat = 0, message = 0;
    std::uint64_t retry_seconds = 0;
};
// Caller must establish authenticated TLS, complete response and cleanup.
BotReply decode_bot_reply(std::string_view body, int status,
                          bool authenticated_complete, const DeliveryState& pending);
}
