#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "wifi_credentials.hpp"

namespace powerwatch {
// Stable byte layout; independent of C++ struct padding and endianness.
// version, enabled, ssid length, password length, SSID[32], password[63].
using WifiRecord = std::array<std::uint8_t, 99>;
enum class WifiRecordState { invalid, disabled, enabled };

constexpr WifiRecordState inspect_wifi_record(const WifiRecord& r) {
    if (r[0] != 1 || r[1] > 1) return WifiRecordState::invalid;
    const std::size_t sl = r[2], pl = r[3];
    if (r[1] == 0) {
        for (std::size_t i = 2; i < r.size(); ++i)
            if (r[i]) return WifiRecordState::invalid;
        return WifiRecordState::disabled;
    }
    if (!wifi_credentials_valid(sl, pl)) return WifiRecordState::invalid;
    for (std::size_t i = 0; i < 32; ++i) {
        if ((i < sl && r[4 + i] == 0) || (i >= sl && r[4 + i] != 0))
            return WifiRecordState::invalid;
    }
    for (std::size_t i = 0; i < 63; ++i) {
        const auto c = r[36 + i];
        if ((i < pl && (c < 32 || c > 126)) || (i >= pl && c != 0))
            return WifiRecordState::invalid;
    }
    return WifiRecordState::enabled;
}
}
