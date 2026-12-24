// Telegram settings from the ESPHome YAML file must pass the same checks
// as a profile from NVS.
#include "telegram_profile.hpp"
#include "telegram_settings.hpp"

#include <cassert>
#include <cstdio>

using namespace powerwatch;

namespace {
constexpr IPv4 meter{192, 168, 1, 10};
constexpr std::int64_t channel = -1001234567890;

bool loads(std::string_view token, std::int64_t chat, TelegramProfile& out) {
    set_telegram_settings({token, chat, {}});
    return load_telegram_profile(true, meter, out);
}
}  // namespace

int main() {
    TelegramProfile profile;
    assert(loads("123456789:test_TOKEN-1", channel, profile));
    assert(profile.meter() == meter && profile.chat() == channel);
    assert(profile.bot() == 123456789 &&
           profile.token() == "123456789:test_TOKEN-1");

    assert(!loads("", channel, profile));                  // Telegram is off
    assert(!loads("no-bot-number", channel, profile));     // not a token
    assert(!loads("123456789:test_TOKEN-1", 0, profile));  // no channel
    assert(profile.token().empty());

    TelegramAdmins admins;
    assert(!load_telegram_admins(admins));  // nobody may send commands
    set_telegram_settings({"1:a", channel, {{77}, 1}});
    assert(load_telegram_admins(admins));
    assert(admins.allows(77) && !admins.allows(78));
    std::puts("Telegram settings from YAML: PASS");
}
