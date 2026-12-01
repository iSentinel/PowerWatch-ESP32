#include "espnow_voltage.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch::espnow;
using namespace powerwatch::management;
namespace {
constexpr VoltageRecord sample{0x0102030405060708ULL,0x1112131415161718ULL,
    0x2122232425262728ULL,{2302,0,no_voltage}};
constexpr VoltageFrame golden{
    'P','W','E','N',1,1,0,0,
    8,7,6,5,4,3,2,1,24,23,22,21,20,19,18,17,
    40,39,38,37,36,35,34,33,254,8,0,0,255,255,0,0};
void roundtrip() {
    VoltageFrame frame{};
    VoltageRecord out{};
    assert(encode(sample,frame) && frame==golden);
    assert(decode(frame.data(),frame.size(),out));
    assert(out.source==sample.source && out.boot==sample.boot &&
        out.sequence==sample.sequence && out.voltage==sample.voltage);
    for(unsigned value=0;value<=4000;++value) {
        auto record=sample; record.voltage[0]=static_cast<std::uint16_t>(value);
        assert(encode(record,frame) && decode(frame.data(),frame.size(),out));
        assert(out.voltage==record.voltage);
    }
    auto record=sample;
    record.source=record.boot=record.sequence=std::numeric_limits<std::uint64_t>::max();
    assert(encode(record,frame) && decode(frame.data(),frame.size(),out));
    assert(out.sequence==record.sequence);
}
void invalid() {
    VoltageRecord out=sample;
    for(std::size_t n=0;n<=41;++n) {
        if(n==golden.size()) continue;
        assert(!decode(golden.data(),n,out) && !out.source);
    }
    assert(!decode(nullptr,golden.size(),out));
    for(auto i:{0,1,2,3,4,5,6,7,38,39}) {
        auto frame=golden; frame[i]^=1;
        assert(!decode(frame.data(),frame.size(),out) && !out.source);
    }
    for(unsigned i=0;i<3;++i) {
        auto frame=golden;
        for(unsigned j=0;j<8;++j) frame[8+8*i+j]=0;
        assert(!decode(frame.data(),frame.size(),out) && !out.source);
        frame=golden;
        frame[32+2*i]=0xa1; frame[33+2*i]=0x0f;
        assert(!decode(frame.data(),frame.size(),out) && !out.source);
    }
    auto record=sample; record.voltage[0]=4001;
    auto frame=golden;
    assert(!encode(record,frame) && frame==VoltageFrame{});
}
void projection() {
    DeviceStatus status{};
    status.network=true; status.uptime_ms=1000; status.voltage=sample.voltage;
    VoltageFrame out{};
    assert(project(sample.source,sample.boot,sample.sequence,status,1000,out));
    assert(out==golden);
    assert(project(sample.source,sample.boot,sample.sequence,status,2000,out));
    assert(!project(1,2,3,status,2001,out) && out==VoltageFrame{});
    assert(!project(1,2,3,status,999,out));
    status.network=false;
    assert(!project(1,2,3,status,1000,out));
    status.network=true; status.voltage={no_voltage,no_voltage,no_voltage};
    assert(project(1,2,3,status,1000,out));
    VoltageRecord decoded{};
    assert(decode(out.data(),out.size(),decoded) && decoded.voltage==status.voltage);
}
}
int main() {
    roundtrip(); invalid(); projection();
    std::puts("ESP-NOW voltage frame: PASS (40 bytes, golden LE, 4001 values, exact framing, freshness)");
}
