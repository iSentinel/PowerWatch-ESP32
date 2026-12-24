#include "telegram_settings.hpp"

#include "secure_wipe.hpp"
#include "telegram_profile.hpp"

#include <algorithm>

namespace powerwatch {
namespace {
TelegramSettings settings;

void put(TelegramProfileRecord& record, unsigned offset, unsigned count,
         std::uint64_t value) {
    for (unsigned i = 0; i < count; ++i)
        record[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}

// Same layout as encode_telegram() in tools/telegram_profile.py, so the
// existing decoder checks the values from YAML too.
TelegramProfileRecord build_record(const IPv4& meter) {
    TelegramProfileRecord record{'P', 'W', 'T', 'G', 1};
    record[5] = static_cast<std::uint8_t>(settings.token.size());
    std::copy(meter.begin(), meter.end(), record.begin() + 8);
    put(record, 12, 8, static_cast<std::uint64_t>(settings.chat));
    put(record, 20, 8, bot_token_id(settings.token));
    std::copy(settings.token.begin(), settings.token.end(),
              record.begin() + 28);
    put(record, 156, 4, delivery_crc(record.data(), 156));
    return record;
}
}  // namespace

void set_telegram_settings(const TelegramSettings& value) { settings = value; }

bool load_telegram_profile(bool admitted, const IPv4& meter,
                           TelegramProfile& out) {
    out.clear();
    if (!admitted || settings.token.empty() || settings.token.size() > 128)
        return false;
    auto record = build_record(meter);
    const bool ok = decode_telegram_profile(record, out);
    secure_wipe(record.data(), record.size());
    return ok;
}

bool load_telegram_admins(TelegramAdmins& out) {
    out = settings.admins;
    return out.count > 0;
}
}  // namespace powerwatch
