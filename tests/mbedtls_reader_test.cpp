#include "mbedtls_reader.hpp"
#include "mbedtls/sha256.h"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
using namespace powerwatch::management;
namespace {
constexpr TlsAdmission yes{9,true,true,true,true};
constexpr TimeAuthority authority{2,1};
constexpr TimeCheck initial{authority,{1796083200,1000},true};
struct Fixture {
    unsigned char bytes[5]{1,2,3,4,5};
    mbedtls_x509_crt cert{{bytes,sizeof(bytes)}};
    mbedtls_ssl_context ssl{0,&cert};
    ReaderPin pin{};
    QualifiedTime clock{authority};
    TimeCheck now=initial;
    Fixture() {
        assert(clock.observe({authority,1,now.local,100,true},now));
        pin.principal=3; pin.policy_revision=7;
        assert(mbedtls_sha256(bytes,sizeof(bytes),pin.leaf.data(),0)==0);
    }
    PeerEvidence read(TlsAdmission gate,const ReaderPin& chosen) {
        return mbedtls_reader(&ssl,gate,chosen,clock,now);
    }
};
void denied(const PeerEvidence& p) {
    assert(!p.connection && !p.principal && !p.policy_revision &&
           !p.enabled && !p.local_peer && !p.tls_verified && !p.reader_role);
}
void gates() {
    Fixture f;
    for(unsigned fault=0;fault<5;++fault) {
        auto g=yes;
        if(fault==0) g.connection=0;
        if(fault==1) g.enabled=false;
        if(fault==2) g.local_peer=false;
        if(fault==3) g.full_handshake=false;
        if(fault==4) g.required_verification=false;
        denied(f.read(g,f.pin));
    }
    denied(mbedtls_reader(nullptr,yes,f.pin,f.clock,f.now));
    auto pin=f.pin; pin.principal=0;
    denied(f.read(yes,pin));
    pin=f.pin; pin.policy_revision=0;
    denied(f.read(yes,pin));
    pin=f.pin; pin.leaf={};
    denied(f.read(yes,pin));
    assert(!f.ssl.verify_calls && !f.ssl.peer_calls);
}
void certificates() {
    Fixture f;
    const auto result=f.read(yes,f.pin);
    assert(result.connection==9 && result.principal==3 &&
           result.policy_revision==7 && result.reader_role && result.tls_verified);
    assert(f.ssl.verify_calls==1 && f.ssl.peer_calls==1);
    f.ssl.verify=1;
    denied(f.read(yes,f.pin));
    assert(f.ssl.peer_calls==1);
    f.ssl.verify=0; f.ssl.leaf=nullptr;
    denied(f.read(yes,f.pin));
    f.ssl.leaf=&f.cert; f.cert.raw.p=nullptr;
    denied(f.read(yes,f.pin));
    f.cert.raw.p=f.bytes; f.cert.raw.len=0;
    denied(f.read(yes,f.pin));
    f.cert.raw.len=max_reader_leaf_bytes+1;
    denied(f.read(yes,f.pin));
    f.cert.raw.len=sizeof(f.bytes);
    for(unsigned i=0;i<f.pin.leaf.size();++i) {
        auto pin=f.pin; pin.leaf[i]^=1;
        denied(f.read(yes,pin));
    }
    f.bytes[0]^=1;
    denied(f.read(yes,f.pin));
}
void time_admission() {
    for(unsigned fault=0;fault<5;++fault) {
        Fixture f;
        if(fault==0) f.clock.invalidate();
        if(fault==1) {
            f.now.local.monotonic_ms+=QualifiedTime::max_age_ms;
            f.now.local.epoch+=QualifiedTime::max_age_ms/1000;
        }
        if(fault==2) f.now.authorized=false;
        if(fault==3) ++f.now.authority.revision;
        if(fault==4) f.now.local.epoch+=3;
        denied(f.read(yes,f.pin));
        assert(!f.ssl.verify_calls && !f.ssl.peer_calls);
    }
    Fixture f;
    QualifiedTime never_qualified(authority);
    denied(mbedtls_reader(&f.ssl,yes,f.pin,never_qualified,f.now));
    assert(!f.ssl.verify_calls);
}
}
int main() {
    gates(); certificates(); time_admission();
    std::puts("mbedTLS reader mock: PASS (gates, verify flags, bounded DER, exact SHA256 leaf, qualified time)");
}
