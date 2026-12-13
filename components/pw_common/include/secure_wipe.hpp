#pragma once
#include <cstddef>

namespace powerwatch {
// Overwrite memory that held a secret (password, token, key) with zeros.
// The volatile pointer stops the compiler from skipping the writes as
// "useless" because the memory is not read afterwards.
inline void secure_wipe(void* memory, std::size_t bytes) {
    auto* p = static_cast<volatile unsigned char*>(memory);
    while (bytes--) *p++ = 0;
}
}  // namespace powerwatch
