#pragma once
#include <array>
#include <cstdint>

namespace powerwatch {
// RFC 8573 subset: NTPv4 48-byte header, 4-byte key ID, 16-byte AES-CMAC.
// No packet parsing, time acceptance, key provisioning or network I/O.
using NtpHeader=std::array<std::uint8_t,48>;
using NtpKey=std::array<std::uint8_t,16>;
using NtpAuthenticatedPacket=std::array<std::uint8_t,68>;
bool ntp_seal(const NtpHeader& header,std::uint32_t key_id,
              const NtpKey& key,NtpAuthenticatedPacket& out);
bool ntp_verify(const NtpAuthenticatedPacket& packet,std::uint32_t expected_id,
                const NtpKey& key,NtpHeader& out);
}
