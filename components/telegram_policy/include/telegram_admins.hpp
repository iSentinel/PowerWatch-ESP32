#pragma once
#include "bot_identity.hpp"
#include "delivery_record.hpp"
#include <array>
#include <cstdint>

namespace powerwatch {

// Telegram users allowed to send commands. Stored in NVS next to the
// Telegram profile ("pw_telegram/admins", see tools/telegram_profile.py).
using TelegramAdminsRecord = std::array<std::uint8_t, 44>;
struct TelegramAdmins {
    std::array<std::int64_t, 4> ids{};
    std::size_t count = 0;

    bool allows(std::int64_t user) const {
        for (std::size_t i = 0; i < count; ++i)
            if (ids[i] == user) return true;
        return false;
    }
};

// Reads an unsigned little-endian number of n bytes at position at.
inline std::uint64_t admins_get(const TelegramAdminsRecord& b, unsigned at, unsigned n) {
    std::uint64_t value = 0;
    for (unsigned i = 0; i < n; ++i) value |= std::uint64_t{b[at + i]} << (8 * i);
    return value;
}

// Layout: "PWTA", version 1, count, 2 zero bytes, 4 x int64 LE, CRC32 LE
// of the first 40 bytes. Unused ID slots must be zero.
inline bool decode_telegram_admins(const TelegramAdminsRecord& b, TelegramAdmins& out) {
    out = {};
    if (b[0] != 'P' || b[1] != 'W' || b[2] != 'T' || b[3] != 'A' || b[4] != 1 ||
        b[5] == 0 || b[5] > 4 || b[6] || b[7] || admins_get(b, 40, 4) != delivery_crc(b.data(), 40))
        return false;
    TelegramAdmins admins;
    admins.count = b[5];
    for (std::size_t i = 0; i < admins.ids.size(); ++i) {
        const auto raw = admins_get(b, 8 + static_cast<unsigned>(i) * 8, 8);
        const bool used = i < admins.count;
        if ((used && (raw == 0 || raw > bot_id_max)) || (!used && raw != 0)) return false;
        admins.ids[i] = static_cast<std::int64_t>(raw);
    }
    out = admins;
    return true;
}

}  // namespace powerwatch
