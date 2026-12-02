#include "ntp_cmac.hpp"
#include "mbedtls/cmac.h"
extern "C" {
#include "mbedtls/constant_time.h"
}
#include <algorithm>

namespace powerwatch {
namespace {
bool tag(const NtpHeader& header,const NtpKey& key,
         std::array<std::uint8_t,16>& out) {
    const auto* cipher=mbedtls_cipher_info_from_type(MBEDTLS_CIPHER_AES_128_ECB);
    return cipher && mbedtls_cipher_cmac(cipher,key.data(),128,
           header.data(),header.size(),out.data())==0;
}
std::uint32_t key_id(const NtpAuthenticatedPacket& packet) {
    std::uint32_t value=0;
    for (unsigned i=48;i<52;++i) value=(value<<8)|packet[i];
    return value;
}
}
bool ntp_seal(const NtpHeader& header,std::uint32_t id,
              const NtpKey& key,NtpAuthenticatedPacket& out) {
    out={};
    std::array<std::uint8_t,16> mac{};
    if (!id || !tag(header,key,mac)) return false;
    std::copy(header.begin(),header.end(),out.begin());
    for (unsigned i=0;i<4;++i)
        out[48+i]=static_cast<std::uint8_t>(id>>(24-8*i));
    std::copy(mac.begin(),mac.end(),out.begin()+52);
    return true;
}
bool ntp_verify(const NtpAuthenticatedPacket& packet,std::uint32_t id,
                const NtpKey& key,NtpHeader& out) {
    out={};
    if (!id || key_id(packet)!=id) return false;
    NtpHeader header{};
    std::copy_n(packet.begin(),header.size(),header.begin());
    std::array<std::uint8_t,16> mac{};
    if (!tag(header,key,mac) ||
        mbedtls_ct_memcmp(mac.data(),packet.data()+52,mac.size())!=0) return false;
    out=header;
    return true;
}
}
