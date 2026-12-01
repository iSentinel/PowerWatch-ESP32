#pragma once
#include "read_session.hpp"
#include "qualified_time.hpp"
#include "mbedtls/ssl.h"
#include <array>

namespace powerwatch::management {
using LeafFingerprint=std::array<unsigned char,32>;
constexpr std::size_t max_reader_leaf_bytes=8192;
struct ReaderPin {
    LeafFingerprint leaf{};
    std::uint64_t principal=0,policy_revision=0;
};
// Independently established by exclusive TLS connection owner.
// Not client-supplied evidence; must be revalidated for current connection.
struct TlsAdmission {
    std::uint64_t connection=0;
    bool enabled=false,local_peer=false;
    bool full_handshake=false,required_verification=false;
};
// Context must be initialized, setup and exclusively owned. Full,
// non-resumed handshake and trust policy are caller prerequisites.
// Clock must also be qualified throughout the actual handshake.
PeerEvidence mbedtls_reader(const mbedtls_ssl_context* ssl,TlsAdmission gate,
                            const ReaderPin& pin,QualifiedTime& clock,TimeCheck now);
}
