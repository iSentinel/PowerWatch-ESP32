#include "fixture_tls_signature.hpp"
#include "fixture_tls_trust.hpp"
#include "ota_p256.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <algorithm>
using namespace powerwatch::management;
namespace {
using Bytes=std::vector<unsigned char>;
using Digest=std::array<unsigned char,32>;
Bytes read(const std::string& path) {
    std::ifstream file(path,std::ios::binary);
    assert(file);
    return Bytes(std::istreambuf_iterator<char>(file),{});
}
Digest digest(const std::string& path) {
    auto bytes=read(path);
    assert(bytes.size()==32);
    Digest out{};
    std::copy(bytes.begin(),bytes.end(),out.begin());
    return out;
}
bool check(const Bytes& bytes,const Digest& reviewed,const Bytes& sig,
           const Bytes& key,const Digest& pin) {
    FixtureApproval out{};
    out.port=8443;
    const bool ok=authenticate_fixture_tls_plan(
        std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size()),
        reviewed,sig.data(),sig.size(),key.data(),key.size(),pin,out);
    if (ok) assert(out.plan==reviewed && out.port==8443 && out.board[0]==0x12);
    else assert(out==FixtureApproval{});
    return ok;
}
}
void trust_cases(const Bytes& raw,const Digest& reviewed,const Bytes& sig,
                 const Bytes& key,const Digest& pin) {
    FixtureTrustBinding binding{};
    binding.board.fill(0x12);
    binding.owner_key=pin;
    binding.generation=7;
    const FixtureTrustObservation good{binding,binding.board,true,true,true};
    auto authenticate=[&](FixtureTlsTrust& trust,const FixtureTrustObservation& evidence,
                          const Digest& hash,const Bytes& data,const Bytes& signature) {
        FixtureApproval output{};
        output.port=8443;
        const bool ok=trust.authenticate(evidence,
            std::string_view(reinterpret_cast<const char*>(data.data()),data.size()),
            hash,signature.data(),signature.size(),key.data(),key.size(),output);
        if (ok) assert(output.plan==hash && output.board==binding.board);
        else assert(output==FixtureApproval{});
        return ok;
    };
    FixtureTlsTrust trusted(binding);
    assert(authenticate(trusted,good,reviewed,raw,sig));
    assert(trusted.check(good));
    trusted.revoke();
    assert(!trusted.check(good));
    for (unsigned fault=0;fault<9;++fault) {
        auto bad=good;
        if (fault==0) bad.present=false;
        if (fault==1) bad.storage_verified=false;
        if (fault==2) bad.identity_verified=false;
        if (fault==3) ++bad.stored.board[0];
        if (fault==4) ++bad.observed_board[0];
        if (fault==5) ++bad.stored.owner_key[0];
        if (fault==6) --bad.stored.generation;
        if (fault==7) ++bad.stored.generation;
        if (fault==8) bad.stored.generation=0;
        FixtureTlsTrust trust(binding);
        assert(!authenticate(trust,bad,reviewed,raw,sig));
        assert(!authenticate(trust,good,reviewed,raw,sig));
    }
    auto another=binding;
    another.board.fill(0x34);
    FixtureTlsTrust wrong_board(another);
    assert(!authenticate(wrong_board,{another,another.board,true,true,true},reviewed,raw,sig));
    FixtureTlsTrust bad_pin(binding);
    auto changed=sig; changed.back()^=1;
    assert(!authenticate(bad_pin,good,reviewed,raw,changed));
    assert(!authenticate(bad_pin,good,reviewed,raw,sig));
    FixtureTlsTrust empty(FixtureTrustBinding{});
    assert(!empty.check(good));
    std::puts("Native TLS trust binding: PASS (exact board/key/generation, sticky denial)");
}
int main(int argc,char** argv) {
    assert(argc==2);
    const std::string folder=argv[1];
    const auto raw=read(folder+"/plan"),sig=read(folder+"/plan.sig");
    const auto key=read(folder+"/p256.der");
    const auto pin=digest(folder+"/pin"),reviewed=digest(folder+"/plan.sha256");
    assert(check(raw,reviewed,sig,key,pin));
    auto changed=raw; changed.back()^=1;
    assert(!check(changed,reviewed,sig,key,pin));
    changed=sig; changed.back()^=1;
    assert(!check(raw,reviewed,changed,key,pin));
    changed=sig; changed.push_back(0);
    assert(!check(raw,reviewed,changed,key,pin));
    changed=sig; changed.pop_back();
    assert(!check(raw,reviewed,changed,key,pin));
    auto wrong=pin; wrong[0]^=1;
    assert(!check(raw,reviewed,sig,key,wrong));
    wrong=reviewed; wrong[0]^=1;
    assert(!check(raw,wrong,sig,key,pin));
    assert(!check(raw,reviewed,sig,read(folder+"/other.der"),pin));
    assert(!check(raw,reviewed,read(folder+"/ota.sig"),key,pin));
    assert(!powerwatch::ota::verify_p256_v2(raw.data(),raw.size(),sig.data(),
        sig.size(),key.data(),key.size(),pin.data(),pin.size()));
    const auto malformed=read(folder+"/malformed");
    assert(!check(malformed,digest(folder+"/malformed.sha256"),
        read(folder+"/malformed.sig"),key,pin));
    assert(!check(raw,reviewed,Bytes{0x30,6,2,1,0,2,1,1},key,pin));
    assert(!check(raw,reviewed,{},key,pin));
    assert(!check(raw,reviewed,sig,{},pin));
    std::puts("Native TLS fixture P-256 approval: PASS (14 cases, domain separation)");
    trust_cases(raw,reviewed,sig,key,pin);
}
