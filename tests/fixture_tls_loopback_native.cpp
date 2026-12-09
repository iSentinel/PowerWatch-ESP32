#include "fixture_tls_loopback.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>
#if defined(MBEDTLS_PSA_CRYPTO_C)
#include "psa/crypto.h"
#endif
using namespace powerwatch;
using namespace powerwatch::management;
namespace {
constexpr TimeAuthority authority{1,1};
struct Live {
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    bool enabled=true;
    static bool gate(void* context) { return static_cast<Live*>(context)->enabled; }
    static TimeCheck now(void* context) {
        const auto& self=*static_cast<Live*>(context);
        const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-self.start).count();
        return {authority,{static_cast<std::int64_t>(std::time(nullptr)),
                           1000+static_cast<std::uint64_t>(ms)},true};
    }
};
FixtureTlsPin::Digest digest(const std::string& path) {
    FixtureTlsPin::Digest value{};
    std::ifstream stream(path,std::ios::binary);
    stream.read(reinterpret_cast<char*>(value.data()),value.size());
    assert(stream.gcount()==static_cast<std::streamsize>(value.size()));
    assert(stream.peek()==std::char_traits<char>::eof());
    return value;
}
}
int main(int argc,char** argv) {
    assert(argc==4);
#if defined(MBEDTLS_PSA_CRYPTO_C)
    assert(psa_crypto_init()==PSA_SUCCESS);
#endif
    const std::string folder=argv[1], mode=argv[3];
    const auto port=std::stoul(argv[2]);
    assert(port>=1024 && port<=65535);
    assert(mode=="valid" || mode=="alternate" || mode=="cancel");
    std::ifstream file(folder+"/fixture-ca.der",std::ios::binary);
    std::vector<unsigned char> der((std::istreambuf_iterator<char>(file)),{});
    assert(!der.empty());
    Live live;
    QualifiedTime clock(authority);
    const auto now=Live::now(&live);
    assert(clock.observe({authority,1,now.local,100,true},now));
    FixtureTlsLoopback owner(digest(folder+"/fixture-ca.sha256"),
        digest(folder+"/server.sha256"),clock,Live::gate,Live::now,&live);
    auto state=owner.start(static_cast<std::uint16_t>(port),der.data(),der.size());
    assert(state==FixtureHandshakeState::pending);
    if(mode=="cancel") live.enabled=false;
    for(unsigned i=0;i<512 && state==FixtureHandshakeState::pending;++i) {
        state=owner.step();
        if(state==FixtureHandshakeState::pending)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(state==(mode=="valid"?FixtureHandshakeState::admitted:FixtureHandshakeState::denied));
    assert(owner.step()==FixtureHandshakeState::denied);
    assert(owner.start(static_cast<std::uint16_t>(port),der.data(),der.size())==FixtureHandshakeState::denied);
    owner.close();
    std::puts("Native QA TLS loopback session: PASS");
}
