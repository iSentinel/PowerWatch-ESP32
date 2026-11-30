#pragma once
#include <array>
#include <string_view>

namespace powerwatch {
using DigestHex = std::array<char, 65>;
using DigestHeader = std::array<char, 768>;
using Sha256 = bool (*)(std::string_view, DigestHex&);
inline constexpr char shelly_uri[] = "/rpc/EM.GetStatus?id=0";

struct DigestChallenge {
    std::string_view realm{}, nonce{}, opaque{};
};

// Strict subset of RFC 7616 used by Shelly: SHA-256, qop=auth,
// configured realm, no Basic, MD5, stale retries or downgrade.
bool parse_digest(std::string_view value, std::string_view realm,
                  DigestChallenge& result);
bool make_digest(const DigestChallenge& challenge, std::string_view password,
                 std::string_view cnonce, Sha256 hash, DigestHeader& output);
void wipe_digest(void* data, std::size_t size);
}
