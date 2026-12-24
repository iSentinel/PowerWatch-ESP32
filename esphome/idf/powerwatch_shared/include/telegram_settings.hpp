#pragma once
#include "telegram_admins.hpp"

#include <cstdint>
#include <string_view>

namespace powerwatch {
// Telegram settings from the YAML file. The token text must stay in memory
// for the whole run (string literals in the generated code do).
struct TelegramSettings {
    std::string_view token{};
    std::int64_t chat = 0;
    TelegramAdmins admins{};
};

// Call once, before the Telegram worker starts.
void set_telegram_settings(const TelegramSettings& settings);
}  // namespace powerwatch
