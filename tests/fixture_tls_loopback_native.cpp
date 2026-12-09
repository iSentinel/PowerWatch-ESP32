#include "fixture_tls_admission_owner.hpp"
#include "fixture_tls_trust.hpp"
#include "fixture_boot_nvs_loopback.hpp"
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
    bool enabled=true,authenticated=false;
    std::uint64_t offset_ms=0;
    bool rollback=false;
    unsigned samples=0;
    FixtureApproval approval{};
    FixtureTlsTrust* trust=nullptr;
    FixtureTrustObservation identity{};
    static FixtureOwnerCheck check(void* context) {
        auto& self=*static_cast<Live*>(context);
        return {{self.approval.board,self.approval.boot,self.enabled && self.authenticated && self.trust && self.trust->check(self.identity),true,true,
                 now(context)},self.approval.commit};
    }
    static ResourceProbe probe(void* context) {
        auto& self=*static_cast<Live*>(context);
        ++self.samples;
        // Synthetic counters: never present as measured host or ESP32 heap.
        return {true,50000,40000,30000,100000,90000,1024,100};
    }
    static bool gate(void* context) { return static_cast<Live*>(context)->enabled; }
    static TimeCheck now(void* context) {
        const auto& self=*static_cast<Live*>(context);
        const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-self.start).count();
        return {authority,{static_cast<std::int64_t>(std::time(nullptr)+self.offset_ms/1000),
                           self.rollback?0:1000+static_cast<std::uint64_t>(ms)+self.offset_ms},true};
    }
};
std::vector<unsigned char> read(const std::string& path) {
    std::ifstream stream(path,std::ios::binary);
    assert(stream);
    return {std::istreambuf_iterator<char>(stream),{}};
}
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
    assert(argc==6);
#if defined(MBEDTLS_PSA_CRYPTO_C)
    assert(psa_crypto_init()==PSA_SUCCESS);
#endif
    const std::string folder=argv[1], mode=argv[3];
    std::ifstream plan_file(argv[2],std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(plan_file)),{});
    const std::string hex=argv[4];
    assert(hex.size()==64);
    FixtureTlsPin::Digest reviewed{};
    for (std::size_t i=0;i<reviewed.size();++i)
        reviewed[i]=static_cast<unsigned char>(std::stoul(hex.substr(i*2,2),nullptr,16));
    FixtureApproval approval{};
    const std::string key_hex=argv[5];
    assert(key_hex.size()==64);
    FixtureTlsPin::Digest trusted_key{};
    for (std::size_t i=0;i<trusted_key.size();++i)
        trusted_key[i]=static_cast<unsigned char>(std::stoul(key_hex.substr(i*2,2),nullptr,16));
    const auto signature=read(std::string(argv[2])+".sig");
    const auto key=read(folder+"/approval.der");
    FixtureTrustBinding expected{};
    expected.board.fill(0x12); expected.owner_key=trusted_key; expected.generation=7;
    auto stored=expected;
    stored.owner_key=digest(folder+"/approval.sha256");
    FixtureTrustObservation identity{stored,stored.board,true,true,true};
    FixtureTlsTrust trust(expected);
    const bool parsed=trust.authenticate(identity,bytes,reviewed,signature.data(),
        signature.size(),key.data(),key.size(),approval);
    if (mode=="tampered" || mode=="bad-signature" || mode=="bad-key-pin") {
        assert(!parsed && approval==FixtureApproval{});
        std::puts("Native invalid approval denied before owner creation: PASS");
        return 0;
    }
    assert(parsed);
    FixtureBootEpoch::BootId boot_id{};
    const auto epoch=test::advance_boot(expected,trust,identity,mode,boot_id);
    if (mode=="boot-commit" || mode=="boot-readback") {
        assert(epoch==FixtureStoreResult::uncertain && boot_id==FixtureBootEpoch::BootId{});
        std::puts("Native uncertain boot denied before owner creation: PASS");
        return 0;
    }
    assert(epoch==FixtureStoreResult::confirmed);
    assert(mode=="valid" || mode=="alternate" || mode=="cancel" || mode=="deadline" ||
           mode=="rollback" || mode=="prior-boot");
    std::ifstream file(folder+"/fixture-ca.der",std::ios::binary);
    std::vector<unsigned char> der((std::istreambuf_iterator<char>(file)),{});
    assert(!der.empty());
    Live live;
    live.authenticated=parsed;
    live.trust=&trust;
    live.identity=identity;
    QualifiedTime clock(authority);
    const auto now=Live::now(&live);
    assert(clock.observe({authority,1,now.local,100,true},now));
    // Independently generated synthetic running identities and cert pins.
    live.approval.commit.fill(0x56);
    live.approval.board.fill(0x12);
    live.approval.boot=boot_id;
    assert(approval.root==digest(folder+"/fixture-ca.sha256"));
    assert(approval.leaf==digest(folder+"/server.sha256"));
    FixtureBootAttempt boot;
    FixtureTlsAdmissionOwner owner(boot,approval,clock,Live::check,&live,Live::probe,&live);
    auto state=owner.start(approval,der.data(),der.size());
    if (mode=="prior-boot") {
        assert(approval.boot!=boot_id && state==FixtureHandshakeState::denied);
        assert(!owner.resources());
        std::puts("Native signed prior boot denied before TLS context: PASS");
        return 0;
    }
    assert(state==FixtureHandshakeState::pending);
    if(mode=="cancel") live.enabled=false;
    if(mode=="deadline") live.offset_ms=10000;
    if(mode=="rollback") live.rollback=true;
    for(unsigned i=0;i<512 && state==FixtureHandshakeState::pending;++i) {
        state=owner.step();
        if(state==FixtureHandshakeState::pending)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(state==(mode=="valid"?FixtureHandshakeState::admitted:FixtureHandshakeState::denied));
    assert(owner.step()==FixtureHandshakeState::denied);
    assert(owner.start(approval,der.data(),der.size())==FixtureHandshakeState::denied);
    FixtureTlsAdmissionOwner replay(boot,approval,clock,Live::check,&live);
    assert(replay.start(approval,der.data(),der.size())==FixtureHandshakeState::denied);
    assert(!replay.resources());
    owner.close();
    assert(owner.resources());
    const auto& observations=owner.resources()->observations();
    const bool handshake_reached=mode=="valid" || mode=="alternate";
    assert(live.samples==(handshake_reached?5U:4U));
    for (std::size_t i=0;i<observations.size();++i) {
        const bool expected=i!=2 || handshake_reached;
        assert(observations[i].attempted==expected);
        assert(observations[i].sample.available==expected);
        if (expected) assert(observations[i].sample.internal_min==40000);
    }
    const auto timing=owner.timing();
    assert(timing.finished);
    assert(timing.valid==(mode!="rollback"));
    if (timing.valid)
        assert(timing.total_ms==timing.setup_ms+timing.connect_ms+
               timing.handshake_ms+timing.cleanup_ms);
    assert(timing.within_budget==(mode!="deadline" && mode!="rollback"));
    if (timing.valid) std::printf("TLS timing ms: setup=%llu connect=%llu handshake_and_tls_release=%llu outer_cleanup=%llu total=%llu\n",
        static_cast<unsigned long long>(timing.setup_ms),
        static_cast<unsigned long long>(timing.connect_ms),
        static_cast<unsigned long long>(timing.handshake_ms),
        static_cast<unsigned long long>(timing.cleanup_ms),
        static_cast<unsigned long long>(timing.total_ms));
    unsigned attempted=0,available=0;
    for (std::size_t i=0;i<observations.size();++i) {
        if (observations[i].attempted) attempted|=1U<<i;
        if (observations[i].sample.available) available|=1U<<i;
    }
    std::printf("TLS fixture session: case=%s outcome=%s timing=%s budget=%u "
                "attempted=%u available=%u source=synthetic",
        mode.c_str(),state==FixtureHandshakeState::admitted?"admitted":"denied",
        timing.valid?"valid":"invalid",static_cast<unsigned>(timing.within_budget),
        attempted,available);
    if (timing.valid)
        std::printf(" setup=%llu connect=%llu handshake=%llu cleanup=%llu total=%llu",
            static_cast<unsigned long long>(timing.setup_ms),
            static_cast<unsigned long long>(timing.connect_ms),
            static_cast<unsigned long long>(timing.handshake_ms),
            static_cast<unsigned long long>(timing.cleanup_ms),
            static_cast<unsigned long long>(timing.total_ms));
    std::puts("");
    std::puts("Native QA TLS loopback session: PASS");
}
