#include "mbedtls_reader.hpp"
#include "mbedtls/sha256.h"
#include <cassert>
#include <cstdio>
using namespace powerwatch::management;
namespace {
constexpr TlsAdmission yes{9,true,true,true,true,true};
struct Fixture {
    unsigned char bytes[5]{1,2,3,4,5};
    mbedtls_x509_crt cert{{bytes,sizeof(bytes)}};
    mbedtls_ssl_context ssl{0,&cert};
    ReaderPin pin{};
    Fixture() {
        pin.principal=3; pin.policy_revision=7;
        assert(mbedtls_sha256(bytes,sizeof(bytes),pin.leaf.data(),0)==0);
    }
};
void denied(const PeerEvidence& p) {
    assert(!p.connection && !p.principal && !p.policy_revision &&
           !p.enabled && !p.local_peer && !p.tls_verified && !p.reader_role);
}
void gates() {
    Fixture f;
    for(unsigned fault=0;fault<6;++fault) {
        auto g=yes;
        if(fault==0) g.connection=0;
        if(fault==1) g.enabled=false;
        if(fault==2) g.local_peer=false;
        if(fault==3) g.trusted_time=false;
        if(fault==4) g.full_handshake=false;
        if(fault==5) g.required_verification=false;
        denied(mbedtls_reader(&f.ssl,g,f.pin));
    }
    denied(mbedtls_reader(nullptr,yes,f.pin));
    auto pin=f.pin; pin.principal=0;
    denied(mbedtls_reader(&f.ssl,yes,pin));
    pin=f.pin; pin.policy_revision=0;
    denied(mbedtls_reader(&f.ssl,yes,pin));
    pin=f.pin; pin.leaf={};
    denied(mbedtls_reader(&f.ssl,yes,pin));
    assert(!f.ssl.verify_calls && !f.ssl.peer_calls);
}
void certificates() {
    Fixture f;
    const auto result=mbedtls_reader(&f.ssl,yes,f.pin);
    assert(result.connection==9 && result.principal==3 &&
           result.policy_revision==7 && result.reader_role && result.tls_verified);
    assert(f.ssl.verify_calls==1 && f.ssl.peer_calls==1);
    f.ssl.verify=1;
    denied(mbedtls_reader(&f.ssl,yes,f.pin));
    assert(f.ssl.peer_calls==1);
    f.ssl.verify=0; f.ssl.leaf=nullptr;
    denied(mbedtls_reader(&f.ssl,yes,f.pin));
    f.ssl.leaf=&f.cert; f.cert.raw.p=nullptr;
    denied(mbedtls_reader(&f.ssl,yes,f.pin));
    f.cert.raw.p=f.bytes; f.cert.raw.len=0;
    denied(mbedtls_reader(&f.ssl,yes,f.pin));
    f.cert.raw.len=max_reader_leaf_bytes+1;
    denied(mbedtls_reader(&f.ssl,yes,f.pin));
    f.cert.raw.len=sizeof(f.bytes);
    for(unsigned i=0;i<f.pin.leaf.size();++i) {
        auto pin=f.pin; pin.leaf[i]^=1;
        denied(mbedtls_reader(&f.ssl,yes,pin));
    }
    f.bytes[0]^=1;
    denied(mbedtls_reader(&f.ssl,yes,f.pin));
}
}
int main() {
    gates(); certificates();
    std::puts("mbedTLS reader mock: PASS (gates, verify flags, bounded DER, exact SHA256 leaf)");
}
