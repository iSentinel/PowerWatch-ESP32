#include "ntp_response.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
namespace {
constexpr std::int64_t epoch=1796083200;
constexpr NtpOrigin origin{1,2,3,4,5,6,7,8};
void word(NtpHeader& h,unsigned pos,std::uint32_t value) {
    for (unsigned i=0;i<4;++i) h[pos+i]=static_cast<std::uint8_t>(value>>(24-8*i));
}
void time(NtpHeader& h,unsigned pos,std::int64_t seconds,std::uint32_t fraction=0) {
    word(h,pos,static_cast<std::uint32_t>(seconds+2208988800LL));
    word(h,pos+4,fraction);
}
NtpHeader response(std::int64_t seconds=epoch) {
    NtpHeader h{};
    h[0]=0x24; h[1]=2;
    word(h,4,6553); word(h,8,3276);
    time(h,16,seconds-1);
    for (unsigned i=0;i<origin.size();++i) h[24+i]=origin[i];
    time(h,32,seconds,0x40000000);
    time(h,40,seconds,0x48000000);
    return h;
}
void valid() {
    NtpEstimate out{};
    const NtpResponseWindow w{origin,1000,1200};
    assert(estimate_ntp_response(response(),w,out));
    assert(out.epoch_ms==epoch*1000+381 && out.captured_ms==1200);
    assert(out.uncertainty_ms==212);
    // The supported epoch range crosses the 2036 NTP seconds wrap.
    constexpr std::int64_t rollover=2085978496;
    assert(estimate_ntp_response(response(rollover),w,out));
    assert(out.epoch_ms==rollover*1000+381);
    assert(estimate_ntp_response(response(rollover+86400),w,out));
}
void fractional_order() {
    const NtpResponseWindow w{origin,1000,1200};
    NtpEstimate out{};
    auto h=response();
    time(h,32,epoch,0x40000001);
    time(h,40,epoch,0x40000000);
    assert(!estimate_ntp_response(h,w,out));
    h=response();
    time(h,16,epoch,0x40000001);
    assert(!estimate_ntp_response(h,w,out));
    h=response();
    time(h,32,epoch,0);
    time(h,40,epoch,858993459U); // just below 200 ms
    assert(estimate_ntp_response(h,w,out));
    time(h,40,epoch,858993460U); // just above 200 ms
    assert(!estimate_ntp_response(h,w,out));
    h=response();
    time(h,16,epoch-1,0);
    time(h,32,epoch-1,0xffffffff);
    time(h,40,epoch,1);
    assert(estimate_ntp_response(h,w,out));
}
void bad() {
    for (unsigned fault=0;fault<18;++fault) {
        auto h=response();
        NtpResponseWindow w{origin,1000,1200};
        switch (fault) {
        case 0:h[0]=0xe4;break;
        case 1:h[0]=0x1c;break;
        case 2:h[0]=0x23;break;
        case 3:h[1]=0;break;
        case 4:h[1]=16;break;
        case 5:h[24]^=1;break;
        case 6:w.origin={};break;
        case 7:w.received_ms=999;break;
        case 8:w.received_ms=1000;break;
        case 9:w.received_ms=1201;break;
        case 10:word(h,4,0x80000000);break;
        case 11:word(h,8,0xffffffff);break;
        case 12:time(h,16,epoch+1);break;
        case 13:time(h,40,epoch-1);break;
        case 14:time(h,40,epoch+1);break;
        case 15:word(h,40,0);word(h,44,0);break;
        case 16:time(h,16,ClockPolicy::earliest-1);break;
        case 17:time(h,40,ClockPolicy::latest);break;
        }
        NtpEstimate out{1,2,3};
        assert(!estimate_ntp_response(h,w,out));
        assert(!out.epoch_ms && !out.captured_ms && !out.uncertainty_ms);
    }
}
}
int main() {
    valid(); bad(); fractional_order();
    std::puts("NTP response estimate: PASS (origin, era wrap, timing bounds, root distance, 18 rejection cases)");
}
