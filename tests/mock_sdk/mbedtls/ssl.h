#pragma once
#include <cstddef>
#include <cstdint>

// Narrow management fixture; no real handshake or X.509 validation.
struct mbedtls_x509_crt {
    struct { unsigned char* p=nullptr; std::size_t len=0; } raw;
};
struct mbedtls_ssl_context {
    std::uint32_t verify=0;
    const mbedtls_x509_crt* leaf=nullptr;
    mutable unsigned verify_calls=0,peer_calls=0;
    int handshake_result=0;
    unsigned handshake_calls=0;
    void (*handshake_hook)(void*)=nullptr;
    void* handshake_context=nullptr;
};
inline std::uint32_t mbedtls_ssl_get_verify_result(const mbedtls_ssl_context* ssl) {
    ++ssl->verify_calls; return ssl->verify;
}
inline const mbedtls_x509_crt* mbedtls_ssl_get_peer_cert(const mbedtls_ssl_context* ssl) {
    ++ssl->peer_calls; return ssl->leaf;
}

constexpr int MBEDTLS_ERR_SSL_WANT_READ=-0x6900;
constexpr int MBEDTLS_ERR_SSL_WANT_WRITE=-0x6880;
inline int mbedtls_ssl_handshake(mbedtls_ssl_context* ssl) {
    ++ssl->handshake_calls;
    if (ssl->handshake_hook) ssl->handshake_hook(ssl->handshake_context);
    return ssl->handshake_result;
}
