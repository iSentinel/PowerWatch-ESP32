#include "fixture_tls_handshake.hpp"
#include "mbedtls/sha256.h"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
using namespace powerwatch::management;
namespace {
constexpr TimeAuthority authority{2,1};
constexpr TimeCheck initial{authority,{1796083200,1000},true};
using State=FixtureHandshakeState;
struct Fixture {
    unsigned char ca_bytes[3]{1,2,3},leaf_bytes[3]{4,5,6};
    mbedtls_x509_crt ca{{ca_bytes,3}},leaf{{leaf_bytes,3}};
    mbedtls_ssl_context ssl{0,&leaf};
    QualifiedTime clock{authority};
    TimeCheck check=initial;
    bool live=true;
    static FixtureTlsPin::Digest digest(unsigned char* bytes) {
        FixtureTlsPin::Digest out{};
        assert(!mbedtls_sha256(bytes,3,out.data(),0));
        return out;
    }
    FixtureTlsPin pin{digest(ca_bytes),digest(leaf_bytes)};
    static bool gate(void* p) { return static_cast<Fixture*>(p)->live; }
    static TimeCheck now(void* p) { return static_cast<Fixture*>(p)->check; }
    FixtureTlsHandshake owner{ssl,pin,clock,gate,now,this};
    Fixture() {
        assert(clock.observe({authority,1,check.local,100,true},check));
        std::uint32_t flags=0;
        assert(!FixtureTlsPin::verify(&pin,&ca,1,&flags));
        assert(!FixtureTlsPin::verify(&pin,&leaf,0,&flags));
    }
    void advance(std::uint64_t ms) {
        check.local.monotonic_ms+=ms;
        check.local.epoch+=static_cast<std::int64_t>(ms/1000);
    }
};
void terminal_and_pending() {
    Fixture f;
    f.ssl.handshake_result=MBEDTLS_ERR_SSL_WANT_READ;
    assert(f.owner.step()==State::pending);
    f.advance(1000);
    f.ssl.handshake_result=MBEDTLS_ERR_SSL_WANT_WRITE;
    assert(f.owner.step()==State::pending);
    f.ssl.handshake_result=0;
    assert(f.owner.step()==State::admitted);
    assert(f.owner.step()==State::denied && f.ssl.handshake_calls==3);
}
void gate_and_time_faults() {
    for (unsigned fault=0;fault<6;++fault) {
        Fixture f;
        if (fault==0) f.live=false;
        if (fault==1) f.clock.invalidate();
        if (fault==2) f.check.authorized=false;
        if (fault>=3) {
            f.ssl.handshake_context=&f;
            if (fault==3) f.ssl.handshake_hook=[](void* p){static_cast<Fixture*>(p)->live=false;};
            if (fault==4) f.ssl.handshake_hook=[](void* p){static_cast<Fixture*>(p)->advance(10000);};
            if (fault==5) f.ssl.handshake_hook=[](void* p){--static_cast<Fixture*>(p)->check.local.monotonic_ms;};
        }
        assert(f.owner.step()==State::denied);
        f.live=true;
        assert(f.owner.step()==State::denied);
        assert(f.ssl.handshake_calls==(fault>=3?1U:0U));
    }
}
void limits_and_errors() {
    Fixture f;
    f.ssl.handshake_result=MBEDTLS_ERR_SSL_WANT_READ;
    for (unsigned i=1;i<FixtureTlsHandshake::max_steps;++i)
        assert(f.owner.step()==State::pending);
    assert(f.owner.step()==State::denied);
    assert(f.owner.step()==State::denied && f.ssl.handshake_calls==128);
    Fixture late;
    late.ssl.handshake_result=MBEDTLS_ERR_SSL_WANT_READ;
    assert(late.owner.step()==State::pending);
    late.advance(10000);
    assert(late.owner.step()==State::denied && late.ssl.handshake_calls==1);
    Fixture error;
    error.ssl.handshake_result=-1;
    assert(error.owner.step()==State::denied && error.ssl.handshake_calls==1);
    Fixture verify;
    verify.ssl.verify=1;
    assert(verify.owner.step()==State::denied && verify.ssl.handshake_calls==1);
}
}
int main() {
    terminal_and_pending(); gate_and_time_faults(); limits_and_errors();
    std::puts("QA fixture TLS handshake owner mock: PASS (time, gate, steps, terminal)");
}
