#include "mbedtls_reader.hpp"
#include "mbedtls/sha256.h"

namespace powerwatch::management {
namespace {
bool configured(const ReaderPin& pin) {
    if(!pin.principal || !pin.policy_revision) return false;
    unsigned present=0;
    for(auto byte:pin.leaf) present|=byte;
    return present!=0;
}
bool admitted(TlsAdmission g) {
    return g.connection && g.enabled && g.local_peer &&
        g.full_handshake && g.required_verification;
}
bool same_leaf(const LeafFingerprint& a,const LeafFingerprint& b) {
    unsigned difference=0;
    for(std::size_t i=0;i<a.size();++i) difference|=a[i]^b[i];
    return difference==0;
}
}
PeerEvidence mbedtls_reader(const mbedtls_ssl_context* ssl,TlsAdmission gate,
                            const ReaderPin& pin,QualifiedTime& clock,TimeCheck now) {
    if(!ssl || !admitted(gate) || !configured(pin) || !clock.trusted(now)) return {};
    if(mbedtls_ssl_get_verify_result(ssl)!=0) return {};
    const auto* leaf=mbedtls_ssl_get_peer_cert(ssl);
    if(!leaf || !leaf->raw.p || !leaf->raw.len || leaf->raw.len>max_reader_leaf_bytes)
        return {};
    // No further SSL API call while borrowing the certificate.
    LeafFingerprint actual{};
    if(mbedtls_sha256(leaf->raw.p,leaf->raw.len,actual.data(),0)!=0 ||
       !same_leaf(actual,pin.leaf)) return {};
    return {gate.connection,pin.principal,pin.policy_revision,true,true,true,true};
}
}
