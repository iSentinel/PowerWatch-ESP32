#include "ntp_response.hpp"

namespace powerwatch {
namespace {
std::uint32_t word(const NtpHeader& h,unsigned offset) {
    std::uint32_t value=0;
    for (unsigned i=0;i<4;++i) value=(value<<8)|h[offset+i];
    return value;
}
struct Stamp {
    std::int64_t epoch=0;
    std::uint32_t fraction=0;
    bool operator<(const Stamp& other) const {
        return epoch<other.epoch || (epoch==other.epoch && fraction<other.fraction);
    }
    std::int64_t ms() const {
        return epoch*1000+static_cast<std::int64_t>((std::uint64_t{fraction}*1000)>>32);
    }
};
bool timestamp(const NtpHeader& h,unsigned pos,Stamp& out) {
    constexpr std::int64_t offset=2208988800LL,era=4294967296LL;
    const auto seconds=word(h,pos),fraction=word(h,pos+4);
    if (!seconds && !fraction) return false;
    auto epoch=static_cast<std::int64_t>(seconds)-offset;
    if (epoch<ClockPolicy::earliest) epoch+=era;
    if (epoch<ClockPolicy::earliest || epoch>=ClockPolicy::latest) return false;
    out={epoch,fraction};
    return true;
}
bool origin_matches(const NtpHeader& h,const NtpOrigin& origin) {
    bool nonzero=false;
    for (unsigned i=0;i<origin.size();++i) {
        if (h[24+i]!=origin[i]) return false;
        nonzero=nonzero || origin[i]!=0;
    }
    return nonzero;
}
}
bool estimate_ntp_response(const NtpHeader& h,const NtpResponseWindow& w,NtpEstimate& out) {
    out={};
    if ((h[0]&0x3f)!=0x24 || (h[0]>>6)!=0 ||
        h[1]<1 || h[1]>15 || !origin_matches(h,w.origin) ||
        w.received_ms<w.sent_ms) return false;
    const auto rtt=w.received_ms-w.sent_ms;
    if (!rtt || rtt>ntp_max_rtt_ms) return false;
    Stamp reference{},receive{},transmit{};
    if (!timestamp(h,16,reference) || !timestamp(h,32,receive) ||
        !timestamp(h,40,transmit) || receive<reference || transmit<receive)
        return false;
    if (transmit.epoch-receive.epoch>1) return false;
    const auto ticks=(transmit.epoch-receive.epoch)*4294967296LL+
        static_cast<std::int64_t>(transmit.fraction)-receive.fraction;
    if (ticks*1000>static_cast<std::int64_t>(rtt)*4294967296LL) return false;
    const auto delay=word(h,4),dispersion=word(h,8);
    if (delay&0x80000000U) return false;
    // Bound rather than assume symmetric network delay. Include source root
    // distance plus conservative provisional local capture/quantization margin.
    const auto error=(std::uint64_t{delay}*1000+131071)/131072+
        (std::uint64_t{dispersion}*1000+65535)/65536+(rtt+1)/2+12;
    if (error>1000) return false;
    const auto estimate=transmit.ms()+static_cast<std::int64_t>(rtt/2);
    if (estimate>=ClockPolicy::latest*1000) return false;
    out={estimate,w.received_ms,static_cast<std::uint32_t>(error)};
    return true;
}
}
