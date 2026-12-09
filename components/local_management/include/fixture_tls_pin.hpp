#pragma once
#include "qualified_time.hpp"
#include "mbedtls/ssl.h"
#include <array>

namespace powerwatch::management {
// QA-only verifier for an exclusive, fresh, non-resumed TLS client.
// Caller configures the isolated root, VERIFY_REQUIRED and exact hostname
// before ssl_setup. No sockets, trust-store mutation or runtime activation.
class FixtureTlsPin {
public:
    using Digest=std::array<unsigned char,32>;
    FixtureTlsPin(const Digest& root,const Digest& leaf):root_(root),leaf_(leaf) {}
    FixtureTlsPin(const FixtureTlsPin&)=delete;
    FixtureTlsPin& operator=(const FixtureTlsPin&)=delete;
    static int verify(void* context,mbedtls_x509_crt* cert,int depth,
                      std::uint32_t* flags);
    // Only after a successful full handshake; qualified time must also
    // have been enforced by the exclusive connection owner throughout.
    bool admitted(const mbedtls_ssl_context* ssl,bool full_handshake,
                  QualifiedTime& clock,TimeCheck now);
private:
    const Digest root_,leaf_;
    bool root_seen_=false,leaf_seen_=false,failed_=false,used_=false;
};
}
