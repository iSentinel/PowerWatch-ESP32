#include "ota_p256.hpp"
#include "p256_exact.hpp"

namespace powerwatch::ota {
bool verify_p256_v2(const std::uint8_t* manifest, std::size_t manifest_size,
                    const std::uint8_t* signature, std::size_t signature_size,
                    const std::uint8_t* key, std::size_t key_size,
                    const std::uint8_t* trusted_key_sha256,
                    std::size_t pin_size) noexcept {
    constexpr char domain[]="PowerWatch OTA manifest P256 v2";
    return crypto::verify_exact_p256(domain,sizeof(domain),2048,manifest,manifest_size,
        signature,signature_size,key,key_size,trusted_key_sha256,pin_size);
}
}
