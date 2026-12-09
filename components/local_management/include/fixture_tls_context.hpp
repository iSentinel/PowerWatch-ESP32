#pragma once
#include "fixture_tls_handshake.hpp"
#include "fixture_tls_bio.hpp"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/x509_crt.h"

namespace powerwatch::management {
// Offline QA context owner. The caller supplies a nonblocking BIO and
// independently qualified time. No socket, client credential or data API.
class FixtureTlsContext {
public:
    using Digest=FixtureTlsPin::Digest;
    FixtureTlsContext(const Digest& root,const Digest& leaf,QualifiedTime& clock,
                      FixtureTlsHandshake::Gate gate,FixtureTlsHandshake::Now now,
                      void* context);
    ~FixtureTlsContext();
    FixtureTlsContext(const FixtureTlsContext&)=delete;
    FixtureTlsContext& operator=(const FixtureTlsContext&)=delete;
    bool setup(const unsigned char* der,std::size_t size,void* bio,
               mbedtls_ssl_send_t* send,mbedtls_ssl_recv_t* receive);
    FixtureHandshakeState step();
    void close();
private:
    bool live();
    bool configure(const unsigned char* der,std::size_t size);
    const Digest root_;
    QualifiedTime& clock_;
    FixtureTlsHandshake::Gate gate_;
    FixtureTlsHandshake::Now now_;
    void* context_;
    mbedtls_entropy_context entropy_;
    mbedtls_ctr_drbg_context random_;
    mbedtls_x509_crt trust_;
    mbedtls_ssl_config config_;
    mbedtls_ssl_context ssl_;
    FixtureTlsBio bio_;
    FixtureTlsPin pin_;
    FixtureTlsHandshake handshake_;
    bool attempted_=false,ready_=false,closed_=false;
};
}
