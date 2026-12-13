#include "history_header.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;

int main() {
    const HistoryScope scope{{192,168,1,10},0x0123456789abcdefULL};
    HistoryHeader header{};
    assert(encode_history_header(scope,header));
    assert(header[4]==24 && header[12]==0xef && header[19]==0x01);
    HistoryScope out{};
    assert(decode_history_header(header,out));
    assert(out.meter==scope.meter && out.boot_id==scope.boot_id);
    assert(history_header_matches(header,scope));
    assert(!history_header_matches(header,{{192,168,1,11},scope.boot_id}));
    assert(!history_header_matches(header,{scope.meter,scope.boot_id+1}));
    assert(!history_header_matches(header,{scope.meter,0}));
    for (std::size_t i=0;i<header.size();++i) {
        for (unsigned bit=0;bit<8;++bit) {
            auto broken=header;
            broken[i]^=static_cast<std::uint8_t>(1U<<bit);
            assert(!decode_history_header(broken,out) && out.boot_id==0);
        }
    }
    // Recalculate CRC to distinguish semantic rejection from corruption.
    auto invalid=header;
    invalid[5]=1;
    auto crc=history_crc(invalid);
    for (unsigned i=0;i<4;++i)
        invalid[20+i]=static_cast<std::uint8_t>(crc>>(8*i));
    assert(!decode_history_header(invalid,out));
    assert(!encode_history_header({{8,8,8,8},1},header));
    assert(!encode_history_header({scope.meter,0},header));
    assert(encode_history_header(
        {scope.meter,std::numeric_limits<std::uint64_t>::max()},header));
    assert(decode_history_header(header,out));
    assert(out.boot_id==std::numeric_limits<std::uint64_t>::max());
    std::puts("History header: PASS (192 bit corruptions and exact scope)");
}
