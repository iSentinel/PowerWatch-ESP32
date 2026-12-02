#pragma once
#include <cstddef>
#include <cstdint>

namespace powerwatch::ota {
// Authenticate exact bytes only. Caller must independently validate canonical
// manifest, layout, release floor and image. No flash or device state access.
bool verify_p256_v2(const std::uint8_t* manifest, std::size_t manifest_size,
                    const std::uint8_t* signature, std::size_t signature_size,
                    const std::uint8_t* key, std::size_t key_size,
                    const std::uint8_t* trusted_key_sha256,
                    std::size_t pin_size) noexcept;
}
