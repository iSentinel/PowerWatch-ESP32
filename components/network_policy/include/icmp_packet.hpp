#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace powerwatch {
using EchoPacket = std::array<std::uint8_t, 16>;
using IPv4 = std::array<std::uint8_t, 4>;

// Initial scope: explicitly configured private IPv4 unicast only.
// Actual subnet-directed broadcast addresses must be excluded by caller.
constexpr bool private_target(const IPv4& ip) {
    return ip[3] != 0 && ip[3] != 255 &&
           (ip[0] == 10 ||
            (ip[0] == 172 && ip[1] >= 16 && ip[1] <= 31) ||
            (ip[0] == 192 && ip[1] == 168));
}

inline std::uint16_t checksum(const std::uint8_t* bytes, std::size_t size) {
    std::uint32_t sum = 0;
    while (size >= 2) {
        sum += (static_cast<unsigned>(bytes[0]) << 8) | bytes[1];
        bytes += 2;
        size -= 2;
    }
    if (size) sum += static_cast<unsigned>(bytes[0]) << 8;
    while (sum >> 16) sum = (sum & 0xffff) + (sum >> 16);
    return static_cast<std::uint16_t>(~sum);
}

inline EchoPacket make_echo(std::uint32_t id, std::uint64_t nonce) {
    EchoPacket packet{};
    packet[0] = 8;
    for (unsigned i = 0; i < 4; ++i)
        packet[4 + i] = static_cast<std::uint8_t>(id >> (24 - 8 * i));
    for (unsigned i = 0; i < 8; ++i)
        packet[8 + i] = static_cast<std::uint8_t>(nonce >> (56 - 8 * i));
    const auto sum = checksum(packet.data(), packet.size());
    packet[2] = static_cast<std::uint8_t>(sum >> 8);
    packet[3] = static_cast<std::uint8_t>(sum);
    return packet;
}

// lwIP IPv4 raw receive includes the IP header. Reject truncated, fragmented,
// malformed, wrong-source or unrelated replies before reading ICMP payload.
inline bool echo_matches(const std::uint8_t* bytes, std::size_t size,
                         const IPv4& target, const EchoPacket& request) {
    if (!bytes || size < 20 || (bytes[0] >> 4) != 4 || bytes[9] != 1)
        return false;
    const std::size_t header = (bytes[0] & 15) * 4U;
    const std::size_t total = (static_cast<unsigned>(bytes[2]) << 8) | bytes[3];
    if (header < 20 || total != size || header + request.size() != total ||
        (bytes[6] & 0x3f) || bytes[7]) return false;
    for (unsigned i = 0; i < 4; ++i)
        if (bytes[12 + i] != target[i]) return false;
    const auto* icmp = bytes + header;
    if (icmp[0] != 0 || icmp[1] != 0 ||
        checksum(icmp, request.size()) != 0) return false;
    for (std::size_t i = 4; i < request.size(); ++i)
        if (icmp[i] != request[i]) return false;
    return true;
}
}
