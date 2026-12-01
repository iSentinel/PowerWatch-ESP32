#include "espnow_checkpoint.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace powerwatch::espnow;
namespace {
constexpr SessionScope scope{1,3,4};
void corruption() {
    CheckpointRecord bytes{};
    assert(encode_checkpoint({scope,10},bytes));
    SessionCheckpoint out{};
    assert(decode_checkpoint(bytes,out) && out.epoch==10);
    for(unsigned i=0;i<bytes.size();++i) {
        for(unsigned bit=0;bit<8;++bit) {
            auto bad=bytes;
            bad[i]^=static_cast<std::uint8_t>(1U<<bit);
            assert(!decode_checkpoint(bad,out) && !out.scope.source);
        }
    }
    assert(!encode_checkpoint({{0,3,4},10},bytes) && bytes==CheckpointRecord{});
    assert(!encode_checkpoint({{1,0,4},10},bytes));
    assert(!encode_checkpoint({{1,3,0},10},bytes));
    assert(!decode_checkpoint({},out));
    for(auto epoch:{std::uint64_t{0},std::numeric_limits<std::uint64_t>::max()}) {
        assert(encode_checkpoint({scope,epoch},bytes));
        assert(decode_checkpoint(bytes,out) && out.epoch==epoch);
    }
}
void fixture() {
    CheckpointRecord bytes{};
    constexpr SessionCheckpoint v{{0x0102030405060708ULL,0x1112131415161718ULL,
        0x2122232425262728ULL},0x3132333435363738ULL};
    assert(encode_checkpoint(v,bytes));
    // Output checked by independent Python struct/zlib fixture.
    for(auto b:bytes) std::printf("%02x",static_cast<unsigned>(b));
    std::puts("");
}
}
int main() { corruption(); fixture(); }
