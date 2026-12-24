#pragma once
#include "bot_reply.hpp"
#include "delivery_chain.hpp"
#include "telegram_admins.hpp"
#include <array>
#include <cstdio>
#include <string_view>

namespace powerwatch {

// sent / resend: the admin's answer after a new channel message whose
// result is unknown (see resolve_unknown_create).
enum class BotCommandKind { ignore, help, status, today, week, outages, schedule, device, chart, sent, resend };

// Only a private text message from an admin is a command. "/cmd@bot"
// and trailing words are accepted; anything else is ignored silently.
inline BotCommandKind classify_command(const BotUpdate& update, const TelegramAdmins& admins) {
    if (!update.private_text || !admins.allows(update.sender)) return BotCommandKind::ignore;
    std::string_view text(update.text.data());
    text = text.substr(0, text.find(' '));
    text = text.substr(0, text.find('@'));
    if (text == "/start" || text == "/help") return BotCommandKind::help;
    if (text == "/status") return BotCommandKind::status;
    if (text == "/today") return BotCommandKind::today;
    if (text == "/week") return BotCommandKind::week;
    if (text == "/outages") return BotCommandKind::outages;
    if (text == "/schedule") return BotCommandKind::schedule;
    if (text == "/device") return BotCommandKind::device;
    if (text == "/chart") return BotCommandKind::chart;
    if (text == "/sent") return BotCommandKind::sent;
    if (text == "/resend") return BotCommandKind::resend;
    return BotCommandKind::ignore;
}

// Commands that are answered with a ready text, see ReportSources.
inline bool is_report(BotCommandKind kind) {
    return kind == BotCommandKind::today || kind == BotCommandKind::week ||
           kind == BotCommandKind::outages || kind == BotCommandKind::schedule ||
           kind == BotCommandKind::device;
}

// The word after the command, for example the code in "/sent 17-1a2b3c4d".
inline std::string_view command_argument(const BotUpdate& update) {
    std::string_view text(update.text.data());
    const auto space = text.find(' ');
    if (space == text.npos) return {};
    text = text.substr(space + 1);
    return text.substr(0, text.find(' '));
}

inline std::string_view help_text() {
    return "Команди:\n/status — напруга зараз\n/today — підсумок дня\n"
           "/week — напруга за 7 днів\n/outages — скільки не було світла\n"
           "/schedule — графік відключень\n/chart — графік напруги за добу\n"
           "/device — стан плати\n/help — ця довідка\n"
           "/sent КОД — повідомлення вже є в каналі\n/resend КОД — надіслати його ще раз\n"
           "КОД бот надсилає разом із питанням.";
}

// Text with the code, sent to every admin once when a new channel message
// has an unknown result. Nothing is posted until one of them answers.
using AdminNotice = std::array<char, 384>;
inline std::string_view unknown_create_text(std::string_view code, AdminNotice& out) {
    const int n = std::snprintf(out.data(), out.size(),
        "Не знаю, чи дійшло останнє повідомлення в канал. Перевірте канал:\n"
        "/sent %.*s — воно там є\n/resend %.*s — його немає, надіслати ще раз",
        static_cast<int>(code.size()), code.data(), static_cast<int>(code.size()), code.data());
    return n > 0 && static_cast<std::size_t>(n) < out.size() ? std::string_view(out.data(), n)
                                                             : std::string_view{};
}

// Answer to /sent or /resend.
inline std::string_view resolve_answer_text(bool done) {
    return done ? "Добре, продовжую."
                : "Код не підходить або питання вже закрите. Нічого не змінено.";
}

// Status answer from the same projection that feeds the channel message.
// The returned text points into projection, so keep projection alive.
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

    bool due(std::uint64_t now) const { return !polled_ || now - last_ >= interval_ms; }

    bool request(std::uint64_t now, BotRequest& out) {
        last_ = now;
        return make_get_updates(polled_ ? offset_ : -1, 0, out);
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
