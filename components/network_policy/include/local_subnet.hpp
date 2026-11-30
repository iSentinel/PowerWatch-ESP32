#pragma once
#include "icmp_packet.hpp"

namespace powerwatch {
constexpr std::uint32_t ipv4_word(const IPv4& ip) {
    std::uint32_t word = 0;
    for (auto byte : ip) word = (word << 8) | byte;
    return word;
}

// Deliberately restrict initial probes to a contiguous /1–/30 local subnet.
constexpr bool local_unicast(const IPv4& target, const IPv4& local,
                             const IPv4& mask) {
    if (!private_target(target) || !private_target(local)) return false;
    const auto a = ipv4_word(target);
    const auto b = ipv4_word(local);
    const auto m = ipv4_word(mask);
    const auto host = ~m;
    if (m == 0 || host < 3 || (host & (host + 1U)) != 0) return false;
    if ((a & m) != (b & m) || a == b) return false;
    return (a & host) != 0 && (a & host) != host &&
           (b & host) != 0 && (b & host) != host;
}
}
