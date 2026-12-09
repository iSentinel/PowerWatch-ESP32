#pragma once
#include <cstddef>
#include <cstdint>
#include "mbedtls/pk.h"
#include "mbedtls/sha256.h"
#include <algorithm>
#include <array>

namespace powerwatch::crypto {
namespace p256_detail {
constexpr std::uint8_t spki_prefix[] = {
    0x30,0x59,0x30,0x13,0x06,0x07,0x2a,0x86,0x48,0xce,0x3d,0x02,0x01,
    0x06,0x08,0x2a,0x86,0x48,0xce,0x3d,0x03,0x01,0x07,0x03,0x42,0x00,0x04};
constexpr std::uint8_t order[] = {
    0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
    0xbc,0xe6,0xfa,0xad,0xa7,0x17,0x9e,0x84,0xf3,0xb9,0xca,0xc2,0xfc,0x63,0x25,0x51};
using Hash = std::array<std::uint8_t,32>;

inline bool integer(const std::uint8_t* data, std::size_t size, std::size_t& pos) {
    if (size-pos < 2 || data[pos++] != 2) return false;
    std::size_t count = data[pos++];
    if (count == 0 || count > 33 || count > size-pos) return false;
    const auto* value = data+pos;
    pos += count;
    if (value[0] & 0x80) return false;
    if (value[0] == 0) {
        if (count == 1 || !(value[1] & 0x80)) return false;
        ++value;
        --count;
    }
    return count < sizeof(order) ||
        (count == sizeof(order) &&
         std::lexicographical_compare(value,value+count,order,order+sizeof(order)));
}

inline bool encoding(const std::uint8_t* signature, std::size_t size) {
    if (size < 8 || size > 72 || signature[0] != 0x30 ||
        signature[1] != size-2) return false;
    std::size_t pos=2;
    return integer(signature,size,pos) && integer(signature,size,pos) && pos==size;
}

inline bool message_hash(const std::uint8_t* manifest, std::size_t size,
                         const char* domain, std::size_t domain_size, Hash& hash) {
    mbedtls_sha256_context context;
    mbedtls_sha256_init(&context);
    const bool ok = mbedtls_sha256_starts(&context,0)==0 &&
        mbedtls_sha256_update(&context,
            reinterpret_cast<const unsigned char*>(domain),domain_size)==0 &&
        mbedtls_sha256_update(&context,manifest,size)==0 &&
        mbedtls_sha256_finish(&context,hash.data())==0;
    mbedtls_sha256_free(&context);
    return ok;
}
}

inline bool verify_exact_p256(const char* domain, std::size_t domain_size,
                    std::size_t max_size, const std::uint8_t* manifest, std::size_t manifest_size,
                    const std::uint8_t* signature, std::size_t signature_size,
                    const std::uint8_t* key, std::size_t key_size,
                    const std::uint8_t* trusted_key_sha256,
                    std::size_t pin_size) noexcept {
    using namespace p256_detail;
    if (!domain || !domain_size || !manifest || !signature || !key || !trusted_key_sha256 ||
        manifest_size==0 || manifest_size>max_size || key_size!=91 || pin_size!=32 ||
        !std::equal(std::begin(spki_prefix),std::end(spki_prefix),key) ||
        !encoding(signature,signature_size)) return false;
    Hash key_hash{}, hash{};
    if (mbedtls_sha256(key,key_size,key_hash.data(),0)!=0 ||
        !std::equal(key_hash.begin(),key_hash.end(),trusted_key_sha256) ||
        !message_hash(manifest,manifest_size,domain,domain_size,hash)) return false;
    mbedtls_pk_context context;
    mbedtls_pk_init(&context);
    const bool ok = mbedtls_pk_parse_public_key(&context,key,key_size)==0 &&
        mbedtls_pk_can_do(&context,MBEDTLS_PK_ECDSA) &&
        mbedtls_pk_get_bitlen(&context)==256 &&
        mbedtls_pk_verify(&context,MBEDTLS_MD_SHA256,hash.data(),hash.size(),
                          signature,signature_size)==0;
    mbedtls_pk_free(&context);
    return ok;
}
}
