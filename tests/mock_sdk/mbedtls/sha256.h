#pragma once
#include <cstddef>
extern "C" unsigned char* SHA256(const unsigned char*, std::size_t, unsigned char*);
inline int mbedtls_sha256(const unsigned char* p, std::size_t n,
                         unsigned char* out, int is224) {
    return !is224 && SHA256(p,n,out) ? 0 : -1;
}
