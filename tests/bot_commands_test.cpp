// Host tests for Telegram commands: getUpdates decoding, request
// building, admin record checks, command choice and polling offsets.
#include "bot_commands.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace powerwatch;

namespace {
std::string update(long long id, long long chat, long long from, const char* text,
                   const char* type = "private") {
    char buf[512];
    std::snprintf(buf, sizeof buf,
        R"({"ok":true,"result":[{"update_id":%lld,"message":{"message_id":7,)"
        R"("from":{"id":%lld,"is_bot":false,"first_name":"A"},)"
        R"("chat":{"id":%lld,"type":"%s"},"date":1,"text":"%s"}}]})",
        id, from, chat, type, text);
    return buf;
}

TelegramAdminsRecord admins_record(std::uint8_t count, std::int64_t first) {
    TelegramAdminsRecord b{};
    std::memcpy(b.data(), "PWTA", 4);
    b[4] = 1;
    b[5] = count;
    for (unsigned i = 0; i < 8; ++i) b[8 + i] = static_cast<std::uint8_t>(first >> (8 * i));
    const auto crc = delivery_crc(b.data(), 40);
    for (unsigned i = 0; i < 4; ++i) b[40 + i] = static_cast<std::uint8_t>(crc >> (8 * i));
    return b;
}

void decoding() {
    BotUpdate u;
    assert(decode_bot_update(update(10, 5, 5, "/status"), 200, true, u));
    assert(u.update_id == 10 && u.chat == 5 && u.sender == 5 && u.private_text);
    assert(std::string(u.text.data()) == "/status");
    assert(decode_bot_update(R"({"ok":true,"result":[]})", 200, true, u) && !u.update_id);
    // Group chat, foreign sender or a very long text: ID kept, no command.
    assert(decode_bot_update(update(11, -5, 5, "/status", "group"), 200, true, u));
    assert(u.update_id == 11 && !u.private_text);
    assert(decode_bot_update(update(12, 6, 5, "/status"), 200, true, u) && !u.private_text);
    assert(decode_bot_update(update(13, 5, 5, std::string(70, 'a').c_str()), 200, true, u));
    assert(u.update_id == 13 && !u.private_text);
    assert(!decode_bot_update(update(10, 5, 5, "/status"), 200, false, u));
    assert(!decode_bot_update(update(10, 5, 5, "/status"), 500, true, u));
    assert(!decode_bot_update(R"({"ok":false,"result":[]})", 200, true, u));
    assert(scan_update_id(R"({"result":[{"update_id":42,"x":)") == 42);
    assert(scan_update_id("{}") == 0);
}

void requests() {
    BotRequest r;
    assert(make_get_updates(-1, 0, r) && r.method == std::string_view("getUpdates"));
    assert(std::string(r.json.data()).find("\"offset\":-1") != std::string::npos);
    assert(!make_get_updates(-2, 0, r) && !make_get_updates(1, 9, r));
    assert(make_private_reply(5, "Привіт \"x\"", r) && r.method == std::string_view("sendMessage"));
    assert(std::string(r.json.data()) == R"({"chat_id":5,"text":"Привіт \"x\""})");
    assert(!make_private_reply(-5, "x", r) && !make_private_reply(5, "", r));
    assert(make_text_message(-5, "x", r, true) &&
           std::string(r.json.data()) == R"({"chat_id":-5,"disable_notification":true,"text":"x"})");
    assert(!make_text_message(0, "x", r));
}

void menu() {
    BotRequest r;
    assert(make_menu_reply(5, "x", r) && r.method == std::string_view("sendMessage"));
    const std::string json(r.json.data(), r.size);
    assert(json.rfind(R"({"chat_id":5,"text":"x","reply_markup":{"keyboard":[["Напруга зараз","Графік)"
                      R"( напруги"],["Підсумок дня",)", 0) == 0);
    const std::string end = R"(["Таблиця за добу","Стан плати"],["Налаштування","Довідка"]],"resize_keyboard":true,"is_persistent":true}})";
    assert(json.size() > end.size() && json.substr(json.size() - end.size()) == end);
    assert(make_menu_reply(5, help_text(), r));
    assert(!make_menu_reply(-5, "x", r) && !r.size);  // not for a channel
    assert(!make_menu_reply(5, std::string(1000, '"'), r) && !r.size);  // too long with the buttons
}

void admins() {
    TelegramAdmins a;
    assert(decode_telegram_admins(admins_record(1, 77), a) && a.count == 1 && a.allows(77));
    assert(!a.allows(78));
    auto bad = admins_record(1, 77);
    bad[9] ^= 1;  // broken CRC
    assert(!decode_telegram_admins(bad, a) && a.count == 0);
    assert(!decode_telegram_admins(admins_record(0, 77), a));
    assert(!decode_telegram_admins(admins_record(2, 77), a));  // second slot is empty
    assert(!decode_telegram_admins(admins_record(1, 0), a));
}

void commands() {
    TelegramAdmins a;
    assert(decode_telegram_admins(admins_record(1, 5), a));
    BotUpdate u;
    const auto kind = [&](const char* text, long long from = 5) {
        assert(decode_bot_update(update(1, from, from, text), 200, true, u));
        return classify_command(u, a);
    };
    assert(kind("/status") == BotCommandKind::status);
    assert(kind("/status@PowerWatchBot") == BotCommandKind::status);
    assert(kind("/sent") == BotCommandKind::sent);
    assert(kind("/resend") == BotCommandKind::resend);
    assert(kind("/start") == BotCommandKind::help && kind("/help now") == BotCommandKind::help);
    assert(kind("/update") == BotCommandKind::ignore);
    assert(kind("/status", 6) == BotCommandKind::ignore);
    assert(kind("status") == BotCommandKind::ignore && kind("/statusx") == BotCommandKind::ignore);
    for (const auto& item : bot_menu) {
        assert(kind(std::string(item.command).c_str()) == item.kind);
        assert(kind(std::string(item.button).c_str()) == item.kind);
        assert(help_text().find(item.command) != std::string_view::npos);
    }
    assert(kind("Напруга") == BotCommandKind::ignore);
    for (const auto* text : {"/settings", "/limits 207-253", "/quiet off", "/report 22:55",
                             "/maintenance 60", "/defaults"})
        assert(is_setting(kind(text)) && is_report(kind(text)) &&
               kind(text, 6) == BotCommandKind::ignore);
    assert(!is_setting(kind("/status")));
    assert(kind("Напруга зараз", 6) == BotCommandKind::ignore);
    VoltageProjection p{};
    assert(status_text(p) == "Немає свіжих даних від Shelly");
    p.context.admitted = true;
    p.context.current = MainsState::absent;
    assert(status_text(p) == "Світла немає");
    assert(help_text().find("/status") != std::string_view::npos);
}

void polling() {
    CommandPoller poller;
    BotRequest r;
    BotUpdate u;
    assert(poller.due(0) && poller.request(0, r));
    assert(std::string(r.json.data()).find("\"offset\":-1") != std::string::npos);
    // The first reply is an old message: dropped, but its ID is skipped.
    auto old = update(20, 5, 5, "/status");
    assert(!poller.accept({old, 200, true}, u));
    assert(!poller.due(1000) && poller.due(CommandPoller::interval_ms));
    assert(poller.request(3000, r));
    assert(std::string(r.json.data()).find("\"offset\":21") != std::string::npos);
    auto fresh = update(21, 5, 5, "/help");
    assert(poller.accept({fresh, 200, true}, u) && u.update_id == 21);
    // A reply the strict decoder refuses still moves the offset on.
    assert(!poller.accept({R"({"ok":true,"result":[{"update_id":30,"bad":1e5}]})", 200, true}, u));
    assert(poller.request(9000, r));
    assert(std::string(r.json.data()).find("\"offset\":31") != std::string::npos);
    assert(!poller.accept({fresh, 200, false}, u));
}
}  // namespace

int main() {
    decoding();
    requests();
    menu();
    admins();
    commands();
    polling();
    std::puts("Telegram commands: PASS (getUpdates, admins, commands, polling offsets)");
}
