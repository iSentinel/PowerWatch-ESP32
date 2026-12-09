#include "fixture_tls_pin.hpp"
#include "mbedtls/sha256.h"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
using namespace powerwatch::management;
namespace {
constexpr TimeAuthority authority{2,1};
constexpr TimeCheck initial{authority,{1796083200,1000},true};
struct Fixture {
    unsigned char root_bytes[3]{1,2,3},leaf_bytes[3]{4,5,6};
    mbedtls_x509_crt root{{root_bytes,3}},leaf{{leaf_bytes,3}};
    mbedtls_ssl_context ssl{0,&leaf};
    QualifiedTime clock{authority};
    TimeCheck now=initial;
    FixtureTlsPin::Digest root_pin{},leaf_pin{};
    Fixture() {
        assert(clock.observe({authority,1,now.local,100,true},now));
        assert(!mbedtls_sha256(root_bytes,3,root_pin.data(),0));
        assert(!mbedtls_sha256(leaf_bytes,3,leaf_pin.data(),0));
    }
    void good(FixtureTlsPin& pin) {
        std::uint32_t flags=0;
        assert(!FixtureTlsPin::verify(&pin,&root,1,&flags));
        assert(!FixtureTlsPin::verify(&pin,&leaf,0,&flags));
    }
};
void callback_faults() {
    for (unsigned fault=0;fault<9;++fault) {
        Fixture f;
        if (fault==0) f.root_pin[0]^=1;
        if (fault==1) f.root_pin={};
        if (fault==2) f.root_pin=f.leaf_pin;
        FixtureTlsPin pin(f.root_pin,f.leaf_pin);
        std::uint32_t flags=fault==3?1:0;
        if (fault==4) f.root.raw.p=nullptr;
        if (fault==5) f.root.raw.len=8193;
        if (fault==6) f.root.raw.len=0;
        if (fault==7) assert(!FixtureTlsPin::verify(&pin,&f.root,1,&flags));
        assert(FixtureTlsPin::verify(&pin,&f.root,fault==8?2:1,&flags)!=0);
        assert(flags==(fault==3?1U:0U));
        assert(!pin.admitted(&f.ssl,true,f.clock,f.now));
        assert(!f.ssl.verify_calls);
    }
}
void completion_faults() {
    for (unsigned fault=0;fault<8;++fault) {
        Fixture f;
        FixtureTlsPin pin(f.root_pin,f.leaf_pin);
        if (fault!=0) f.good(pin);
        if (fault==2) f.clock.invalidate();
        if (fault==3) f.ssl.verify=1;
        if (fault==4) f.now.local.monotonic_ms+=QualifiedTime::max_age_ms;
        if (fault==6) f.ssl.leaf=&f.root;
        if (fault==7) f.ssl.leaf=nullptr;
        const bool admitted=pin.admitted(fault==5?nullptr:&f.ssl,fault!=1,f.clock,f.now);
        assert(!admitted);
        assert(!pin.admitted(&f.ssl,true,f.clock,f.now));
    }
}
}
int main() {
    Fixture f;
    FixtureTlsPin pin(f.root_pin,f.leaf_pin);
    f.good(pin);
    assert(pin.admitted(&f.ssl,true,f.clock,f.now));
    assert(!pin.admitted(&f.ssl,true,f.clock,f.now));
    callback_faults();
    completion_faults();
    FixtureTlsPin wrong(f.root_pin,f.leaf_pin);
    std::uint32_t flags=0;
    assert(!FixtureTlsPin::verify(&wrong,&f.root,1,&flags));
    f.leaf_bytes[0]^=1;
    assert(FixtureTlsPin::verify(&wrong,&f.leaf,0,&flags)!=0);
    assert(!wrong.admitted(&f.ssl,true,f.clock,f.now));
    std::puts("QA fixture TLS pin mock: PASS (callback faults, exact CA/leaf, one-shot admission)");
}
