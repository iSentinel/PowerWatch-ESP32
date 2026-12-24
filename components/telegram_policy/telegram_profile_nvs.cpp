// Reads the Telegram profile and the admin list from NVS. The ESPHome build
// leaves this file out and takes both from its YAML configuration.
#include "telegram_profile.hpp"
#include "nvs.h"
#include "secure_wipe.hpp"

namespace powerwatch {
bool load_telegram_profile(bool admitted, const IPv4& meter,
                           TelegramProfile& out) {
    out.clear();
    if (!admitted || !private_target(meter)) return false;
    nvs_handle_t h{};
    if (nvs_open("pw_telegram", NVS_READONLY, &h) != ESP_OK) return false;
    TelegramProfileRecord b{};
    std::size_t size = b.size();
    const bool ok = nvs_get_blob(h, "profile", b.data(), &size) == ESP_OK &&
                    size == b.size() && decode_telegram_profile(b, out) &&
                    out.meter() == meter;
    nvs_close(h);
    secure_wipe(b.data(), b.size());
    if (!ok) out.clear();
    return ok;
}

bool load_telegram_admins(TelegramAdmins& out) {
    out = {};
    nvs_handle_t h{};
    if (nvs_open("pw_telegram", NVS_READONLY, &h) != ESP_OK) return false;
    TelegramAdminsRecord b{};
    std::size_t size = b.size();
    const bool ok = nvs_get_blob(h, "admins", b.data(), &size) == ESP_OK &&
                    size == b.size() && decode_telegram_admins(b, out);
    nvs_close(h);
    return ok;
}
}
