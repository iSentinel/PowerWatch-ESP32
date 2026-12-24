#pragma once
#include "shelly_decode.hpp"
#include "icmp_packet.hpp"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include "esp_err.h"

namespace powerwatch {
struct ShellyResult {
    ShellyReading reading{};
    esp_err_t error = ESP_FAIL;
    int status = 0;
    bool cleanup_ok = true;
};

struct ShellyAuth {
    std::string_view realm{}, password{};
    bool required = false;
};

// Remembers the meter's last Digest challenge between reads, so the next
// read is signed at once (one HTTP request instead of two). Not secret:
// it holds only the challenge text and the request counter.
struct DigestSession {
    std::array<char, 513> challenge{};
    std::size_t length = 0;
    std::uint32_t nonce_count = 0;  // 0 means "no usable challenge yet"
};

// Single owner, fixed LAN GET. If required, challenge and response are
// mandatory; never pass raw credentials to SDK or fall back to Basic.
// With a session, a stored nonce is reused; a 401 with a fresh challenge
// is answered once more, so one read makes at most two requests.
ShellyResult read_shelly(const IPv4& target, bool opt_in,
                         const std::atomic_bool& cancel, ShellyAuth auth = {},
                         DigestSession* session = nullptr);
}
