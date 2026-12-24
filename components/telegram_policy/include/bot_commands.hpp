#pragma once
#include "bot_reply.hpp"
#include "delivery_chain.hpp"
#include "telegram_admins.hpp"
#include "text_writer.hpp"
#include <array>
#include <cstdio>
#include <string_view>

namespace powerwatch {

// sent / resend: the admin's answer after a new channel message whose
// result is unknown (see resolve_unknown_create).
// limits, quiet, report_time, pause, defaults: change a setting, see SettingsEditor.
enum class BotCommandKind {
    ignore, help, status, today, week, quality, events, outages, schedule, device, chart, table, sent, resend,
    settings, limits, quiet, report_time, pause, defaults
};

// A command and its button in the menu. A button sends its own text, so both
// mean the same. To add a command to the menu, add a line here.
struct MenuItem {
    BotCommandKind kind;
    std::string_view command, button;
};
inline constexpr std::array<MenuItem, 12> bot_menu{{
    {BotCommandKind::status, "/status", "Напруга зараз"},
    {BotCommandKind::chart, "/chart", "Графік напруги"},
    {BotCommandKind::today, "/today", "Підсумок дня"},
    {BotCommandKind::week, "/week", "За 7 днів"},
    {BotCommandKind::quality, "/quality", "Якість напруги"},
    {BotCommandKind::events, "/events", "Події напруги"},
    {BotCommandKind::schedule, "/schedule", "Графік відключень"},
    {BotCommandKind::outages, "/outages", "Скільки не було світла"},
    {BotCommandKind::table, "/export", "Таблиця за добу"},
    {BotCommandKind::device, "/device", "Стан плати"},
    {BotCommandKind::settings, "/settings", "Налаштування"},
    {BotCommandKind::help, "/help", "Довідка"},
}};

// Only a private text message from an admin is a command. "/cmd@bot"
// and trailing words are accepted; anything else is ignored silently.
inline BotCommandKind classify_command(const BotUpdate& update, const TelegramAdmins& admins) {
    if (!update.private_text || !admins.allows(update.sender)) return BotCommandKind::ignore;
    const std::string_view text(update.text.data());
    auto command = text.substr(0, text.find(' '));
    command = command.substr(0, command.find('@'));
    for (const auto& item : bot_menu)
        if (command == item.command || text == item.button) return item.kind;
    if (command == "/start") return BotCommandKind::help;
    if (command == "/sent") return BotCommandKind::sent;
    if (command == "/resend") return BotCommandKind::resend;
    if (command == "/limits") return BotCommandKind::limits;
    if (command == "/quiet") return BotCommandKind::quiet;
    if (command == "/report") return BotCommandKind::report_time;
    if (command == "/maintenance") return BotCommandKind::pause;
    if (command == "/defaults") return BotCommandKind::defaults;
    return BotCommandKind::ignore;
}

// Commands about the settings of the board, see SettingsEditor.
inline bool is_setting(BotCommandKind kind) {
    return kind == BotCommandKind::settings || kind == BotCommandKind::limits ||
           kind == BotCommandKind::quiet || kind == BotCommandKind::report_time ||
           kind == BotCommandKind::pause || kind == BotCommandKind::defaults;
}

// Commands that are answered with a ready text, see ReportSources.
inline bool is_report(BotCommandKind kind) {
    return kind == BotCommandKind::today || kind == BotCommandKind::week ||
           kind == BotCommandKind::quality || kind == BotCommandKind::events ||
           kind == BotCommandKind::outages || kind == BotCommandKind::schedule ||
           kind == BotCommandKind::device || is_setting(kind);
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
           "/week — напруга за 7 днів\n/quality — як часто напруга поза межами\n/events — коли вона була поза межами\n/outages — скільки не було світла\n"
           "/schedule — графік відключень\n/chart — графік напруги за добу\n"
           "/export — таблиця напруги за добу\n/device — стан плати\n/settings — налаштування\n/help — ця довідка\n"
           "/sent КОД — повідомлення вже є в каналі\n/resend КОД — надіслати його ще раз\n"
           "КОД бот надсилає разом із питанням.";
}

// Private answer that also shows the menu buttons under the input field, two
// in a row. They stay there until the bot sends other ones.
inline bool make_menu_reply(std::int64_t chat, std::string_view text, BotRequest& out) {
    if (!make_private_reply(chat, text, out)) return false;
    --out.size;  // the closing bracket comes after the buttons
    TextWriter json(out.json.data() + out.size, out.json.size() - out.size);
    json.add(",\"reply_markup\":{\"keyboard\":[");
    for (std::size_t i = 0; i < bot_menu.size(); ++i) {
        const auto& button = bot_menu[i].button;
        json.add("%s\"%.*s\"%s", i % 2 ? "," : i ? ",[" : "[", static_cast<int>(button.size()),
                 button.data(), i % 2 || i + 1 == bot_menu.size() ? "]" : "");
    }
    json.add("],\"resize_keyboard\":true,\"is_persistent\":true}}");
    out.size += json.view().size();
    if (json.view().empty()) out = {};  // no room for the buttons
    return out.size != 0;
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
