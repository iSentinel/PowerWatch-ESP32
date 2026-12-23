#pragma once
#include "bot_reply.hpp"
#include "delivery_chain.hpp"
#include "telegram_admins.hpp"
#include <string_view>

namespace powerwatch {

enum class BotCommandKind { ignore, help, status };

// Only a private text message from an admin is a command. "/cmd@bot"
// and trailing words are accepted; anything else is ignored silently.
inline BotCommandKind classify_command(const BotUpdate& update, const TelegramAdmins& admins) {
    if (!update.private_text || !admins.allows(update.sender)) return BotCommandKind::ignore;
    std::string_view text(update.text.data());
    text = text.substr(0, text.find(' '));
    text = text.substr(0, text.find('@'));
    if (text == "/start" || text == "/help") return BotCommandKind::help;
    if (text == "/status") return BotCommandKind::status;
    return BotCommandKind::ignore;
}

inline std::string_view help_text() {
    return "Команди:\n/status — напруга зараз\n/help — ця довідка";
}

// Status answer from the same projection that feeds the channel message.
inline std::string_view status_text(const VoltageProjection& projection) {
    if (projection.size) return projection.view();
    if (projection.context.admitted && projection.context.current == MainsState::absent)
        return "Світла немає";
    if (projection.context.admitted && projection.context.current == MainsState::partial)
        return "Світло є не на всіх фазах";
    return "Немає свіжих даних від Shelly";
}

// Polls getUpdates one message at a time. The first poll asks for the
// newest update only (offset -1) and drops it, so commands sent while
// the board was off are not run after a boot.
class CommandPoller {
public:
    static constexpr std::uint64_t interval_ms = 3000;
    static constexpr unsigned wait_s = 5;  // Telegram long-poll time

    bool due(std::uint64_t now) const { return !polled_ || now - last_ >= interval_ms; }

    bool request(std::uint64_t now, BotRequest& out) {
        last_ = now;
        return make_get_updates(polled_ ? offset_ : -1, polled_ ? wait_s : 0, out);
    }

    // Returns the update to act on, if any. Always moves past a decoded
    // or scanned update ID so one bad message cannot block polling.
    bool accept(const BotResponseView& reply, BotUpdate& out) {
        out = {};
        const bool first = !polled_;
        if (!reply.authenticated_complete) return false;
        std::int64_t id = 0;
        if (decode_bot_update(reply.body, reply.status, true, out)) id = out.update_id;
        else if (reply.status == 200) id = scan_update_id(reply.body);
        polled_ = true;
        if (id > 0 && id + 1 > offset_) offset_ = id + 1;
        const bool usable = !first && out.update_id > 0 && out.private_text;
        if (!usable) out = {};
        return usable;
    }

private:
    std::int64_t offset_ = 0;
    std::uint64_t last_ = 0;
    bool polled_ = false;
};

}  // namespace powerwatch
