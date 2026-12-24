#pragma once
#include "delivery_transaction.hpp"
#include "delivery_retry.hpp"
#include <array>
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
// One incoming update from getUpdates (requested with limit=1).
struct BotUpdate {
    std::int64_t update_id = 0;  // 0: the reply held no update
    std::int64_t chat = 0;       // private chat of the sender
    std::int64_t sender = 0;     // Telegram user ID of the sender
    std::array<char, 65> text{};  // message text, empty if too long or absent
    bool private_text = false;   // a text message in a private chat
};

// Decode a complete authenticated getUpdates reply. False if the reply
// is not a valid "ok" answer. An update that is not a usable private text
// message still gives its update_id, so polling moves past it.
bool decode_bot_update(std::string_view body, int status,
                       bool authenticated_complete, BotUpdate& out);

// Last resort for a reply that the strict decoder refuses: find the first
// "update_id" number so one bad update cannot block polling. 0 if none.
std::int64_t scan_update_id(std::string_view body);

// Caller must establish authenticated TLS, complete response and cleanup.
BotReply decode_bot_reply(std::string_view body, int status,
                          bool authenticated_complete, const DeliveryState& pending);
}
