#include "ntp_session.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
namespace {
constexpr IPv4 server{192,168,1,23};
constexpr TimeAuthority authority{7,3};
constexpr NtpKey key{0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
                     0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
constexpr std::uint64_t base=0x0102030405060708ULL;
void word(NtpHeader& h,unsigned pos,std::uint32_t value) {
    for (unsigned i=0;i<4;++i) h[pos+i]=static_cast<std::uint8_t>(value>>(24-8*i));
}
NtpAuthenticatedPacket response(const NtpAuthenticatedPacket& req) {
    NtpHeader h{};
    assert(ntp_verify(req,7,key,h) && h[0]==0x23);
    NtpHeader r{};
    r[0]=0x24; r[1]=2;
    const auto seconds=static_cast<std::uint32_t>(1796083200LL+2208988800LL);
    word(r,16,seconds-1); word(r,32,seconds); word(r,40,seconds);
    std::copy_n(h.begin()+40,8,r.begin()+24);
    NtpAuthenticatedPacket result{};
    assert(ntp_seal(r,7,key,result));
    return result;
}
void normal() {
    NtpSession s(authority,server,7,key,base,true);
    NtpAuthenticatedPacket req{};
    ExternalTimeSample out{};
    assert(!s.begin(0,false,req) && req==NtpAuthenticatedPacket{});
    assert(s.begin(0,true,req) && s.pending());
    const auto old=response(req);
    NtpAuthenticatedPacket scratch{};
    assert(!s.begin(1,true,scratch));
    assert(s.accept(old.data(),old.size(),server,123,100,true,out));
    assert(out.verified && out.sequence==1 && out.authority==authority);
    assert(out.epoch_ms==1796083200050LL && out.captured_ms==100);
    assert(!s.accept(old.data(),old.size(),server,123,101,true,out) && !out.verified);
    assert(!s.begin(59999,true,req));
    assert(s.begin(60000,true,req));
    const auto current=response(req);
    assert(!s.accept(old.data(),old.size(),server,123,60100,true,out));
    assert(!s.accept(current.data(),current.size(),server,123,60100,true,out));
    assert(s.begin(120000,true,req));
    const auto fresh=response(req);
    assert(s.accept(fresh.data(),fresh.size(),server,123,120100,true,out));
    assert(out.sequence==3);
}
void reject() {
    for (unsigned fault=0;fault<8;++fault) {
        NtpSession s(authority,server,7,key,base,true);
        NtpAuthenticatedPacket req{};
        assert(s.begin(1000,true,req));
        auto packet=response(req);
        auto peer=server;
        std::uint16_t port=123;
        std::size_t size=packet.size();
        bool admitted=true;
        std::uint64_t now=1100;
        const std::uint8_t* ptr=packet.data();
        switch (fault) {
        case 0:packet[67]^=1;break;
        case 1:peer[3]=24;break;
        case 2:port=124;break;
        case 3:--size;break;
        case 4:++size;break;
        case 5:admitted=false;break;
        case 6:now=1201;break;
        case 7:ptr=nullptr;break;
        }
        ExternalTimeSample out{};
        assert(!s.accept(ptr,size,peer,port,now,admitted,out));
        assert(!out.verified && !s.pending());
    }
}
void lifecycle() {
    NtpAuthenticatedPacket req{};
    NtpSession disabled(authority,server,7,key,base);
    assert(!disabled.begin(0,true,req));
    NtpSession invalid(authority,server,7,NtpKey{},base,true);
    assert(!invalid.begin(0,true,req));
    NtpSession wrap(authority,server,7,key,std::numeric_limits<std::uint64_t>::max(),true);
    assert(!wrap.begin(0,true,req) && wrap.locked());
    NtpSession s(authority,server,7,key,base,true);
    assert(s.begin(1000,true,req));
    s.cancel(1001);
    assert(!s.pending() && !s.begin(60999,true,req));
    assert(s.begin(61000,true,req));
    s.cancel(60999);
    assert(s.locked() && !s.pending() && !s.begin(120000,true,req));
}
}
int main() {
    normal(); reject(); lifecycle();
    std::puts("Native authenticated NTP session: PASS (scope, replay, one-shot, cadence, cancel, bounds)");
}
