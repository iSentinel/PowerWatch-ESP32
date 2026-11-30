#pragma once
#include <cstdint>
#include <limits>
#include <string_view>

namespace powerwatch {
// Delta-seconds only. Invalid and HTTP-date values return zero.
constexpr std::uint64_t retry_after_ms(std::string_view value) {
    if (value.empty() || value.size() > 20) return 0;
    std::uint64_t seconds = 0;
    constexpr auto max = std::numeric_limits<std::uint64_t>::max() / 1000;
    for (const char c : value)
        if (c < '0' || c > '9') return 0;
    for (const char c : value) {
        const auto digit = static_cast<unsigned>(c - '0');
        if (seconds > (max - digit) / 10) return max * 1000;
        seconds = seconds * 10 + digit;
    }
    return seconds * 1000;
}
}
