#include "fixture_boot_codec.hpp"
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace powerwatch::management;
namespace {
FixtureBootRecord example() {
    FixtureBootRecord r{};
    r.trust.board.fill(0x12); r.trust.owner_key.fill(0x34);
    r.trust.generation=0x0102030405060708ULL;
    r.sequence=0x1112131415161718ULL;
    r.entropy.fill(0x56);
    return r;
}
// Independent bit-at-a-time CRC reference for deliberately resealed faults.
void reseal(FixtureBootBytes& b) {
    std::uint32_t crc=~0U;
    for (unsigned i=0;i<80;++i) {
        for (unsigned bit=0;bit<8;++bit) {
            const bool mix=(crc&1U)!=((b[i]>>bit)&1U);
            crc>>=1;
            if (mix) crc^=0xedb88320U;
        }
    }
    crc=~crc;
    for (unsigned i=0;i<4;++i) b[80+i]=static_cast<unsigned char>(crc>>(8*i));
}
void reject(const unsigned char* b,std::size_t n) {
    auto output=example();
    assert(!decode_fixture_boot(b,n,output));
    assert(output==FixtureBootRecord{});
}
void roundtrip() {
    auto r=example();
    FixtureBootBytes b{};
    assert(encode_fixture_boot(r,b));
    assert(b[0]=='P' && b[3]=='B' && b[4]==1 && b[56]==8 && b[63]==1);
    assert(b[64]==0x18 && b[71]==0x11);
    auto expected=b;
    reseal(expected);
    assert(expected==b);
    FixtureBootRecord decoded{};
    assert(decode_fixture_boot(b.data(),b.size(),decoded) && decoded==r);
    r.sequence=0; r.entropy={};
    assert(encode_fixture_boot(r,b));
    assert(decode_fixture_boot(b.data(),b.size(),decoded) && decoded==r);
    r.sequence=~std::uint64_t{0}; r.entropy.fill(1);
    assert(encode_fixture_boot(r,b));
    assert(decode_fixture_boot(b.data(),b.size(),decoded) && decoded==r);
}
void corrupt() {
    FixtureBootBytes b{};
    assert(encode_fixture_boot(example(),b));
    for (unsigned i=0;i<b.size();++i)
        for (unsigned bit=0;bit<8;++bit) {
            auto changed=b;
            changed[i]^=static_cast<unsigned char>(1U<<bit);
            reject(changed.data(),changed.size());
        }
    for (std::size_t size=0;size<b.size();++size) reject(b.data(),size);
    reject(b.data(),b.size()+1);
    reject(nullptr,b.size());
}
void resealed() {
    FixtureBootBytes b{};
    assert(encode_fixture_boot(example(),b));
    for (unsigned fault=0;fault<10;++fault) {
        auto changed=b;
        if (fault==0) changed[0]='X';
        if (fault==1) changed[4]=2;
        if (fault>=2 && fault<=4) changed[fault+3]=1;
        if (fault==5) std::fill_n(changed.begin()+8,16,0);
        if (fault==6) std::fill_n(changed.begin()+24,32,0);
        if (fault==7) std::fill_n(changed.begin()+56,8,0);
        if (fault==8) std::fill_n(changed.begin()+64,8,0);
        if (fault==9) std::fill_n(changed.begin()+72,8,0);
        reseal(changed);
        reject(changed.data(),changed.size());
    }
    auto r=example();
    r.entropy={};
    assert(!encode_fixture_boot(r,b) && b==FixtureBootBytes{});
}
}
int main() {
    roundtrip(); corrupt(); resealed();
    std::puts("TLS boot record codec: PASS (672 bit flips, length, resealed semantic faults)");
}
