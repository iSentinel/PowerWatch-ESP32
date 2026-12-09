#include "fixture_tls_pin.hpp"
#include "mbedtls/sha256.h"

namespace powerwatch::management {
namespace {
bool matches(const mbedtls_x509_crt* cert,const FixtureTlsPin::Digest& pin) {
    if (!cert || !cert->raw.p || !cert->raw.len || cert->raw.len>8192) return false;
    FixtureTlsPin::Digest actual{};
    if (mbedtls_sha256(cert->raw.p,cert->raw.len,actual.data(),0)!=0) return false;
    unsigned present=0,difference=0;
    for (std::size_t i=0;i<pin.size();++i) {
        present|=pin[i];
        difference|=pin[i]^actual[i];
    }
    return present && !difference;
}
}
int FixtureTlsPin::verify(void* context,mbedtls_x509_crt* cert,int depth,
                          std::uint32_t* flags) {
    if (!context) return -1;
    auto& self=*static_cast<FixtureTlsPin*>(context);
    if (self.failed_ || self.used_ || !flags || *flags || depth<0 || depth>1 ||
        self.root_==self.leaf_) {
        self.failed_=true;
        return -1;
    }
    auto& seen=depth==0?self.leaf_seen_:self.root_seen_;
    if (seen || !matches(cert,depth==0?self.leaf_:self.root_)) {
        self.failed_=true;
        return -1;
    }
    seen=true;
    return 0;
}
bool FixtureTlsPin::admitted(const mbedtls_ssl_context* ssl,bool full_handshake,
                             QualifiedTime& clock,TimeCheck now) {
    if (used_) return false;
    used_=true;
    return !failed_ && root_seen_ && leaf_seen_ && ssl && full_handshake &&
        clock.trusted(now) && mbedtls_ssl_get_verify_result(ssl)==0 &&
        matches(mbedtls_ssl_get_peer_cert(ssl),leaf_);
}
}
