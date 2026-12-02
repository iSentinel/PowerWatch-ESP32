#include "ntp_session.hpp"
#include "mbedtls/platform_util.h"
#include <algorithm>
#include <limits>

namespace powerwatch {
NtpSession::NtpSession(TimeAuthority authority,const IPv4& server,std::uint32_t id,
                       const NtpKey& key,std::uint64_t base,bool opt_in)
    : authority_(authority),server_(server),id_(id),key_(key),base_(base) {
    enabled_=opt_in && authority.source && authority.revision && private_target(server) &&
        id && base && std::any_of(key.begin(),key.end(),[](auto b){return b!=0;});
    if (!enabled_) mbedtls_platform_zeroize(key_.data(),key_.size());
}
NtpSession::~NtpSession() {
    mbedtls_platform_zeroize(key_.data(),key_.size());
}
bool NtpSession::advance(std::uint64_t now) {
    if (!enabled_ || locked_) return false;
    if (seen_ && now<last_) {
        locked_=true; pending_=false; origin_={};
        return false;
    }
    seen_=true; last_=now;
    return true;
}
bool NtpSession::begin(std::uint64_t now,bool admitted,NtpAuthenticatedPacket& out) {
    out={};
    if (!advance(now) || !admitted || pending_ ||
        (sequence_ && now-sent_<interval_ms)) return false;
    if (sequence_>=std::numeric_limits<std::uint64_t>::max()-base_) {
        locked_=true; return false;
    }
    ++sequence_;
    const auto value=base_+sequence_;
    NtpHeader header{};
    header[0]=0x23; // version 4, client mode
    for (unsigned i=0;i<origin_.size();++i) {
        origin_[i]=static_cast<std::uint8_t>(value>>(56-8*i));
        header[40+i]=origin_[i];
    }
    sent_=now;
    if (!ntp_seal(header,id_,key_,out)) {
        origin_={}; locked_=true; return false;
    }
    pending_=true;
    return true;
}
bool NtpSession::accept(const std::uint8_t* bytes,std::size_t size,const IPv4& peer,
                        std::uint16_t port,std::uint64_t now,bool admitted,ExternalTimeSample& out) {
    out={};
    if (!advance(now) || !pending_) return false;
    const NtpResponseWindow window{origin_,sent_,now};
    pending_=false; origin_={}; // consume every attempt, including failures
    NtpAuthenticatedPacket packet{};
    if (!admitted || peer!=server_ || port!=123 || !bytes || size!=packet.size() ||
        now-sent_>ntp_max_rtt_ms) return false;
    std::copy_n(bytes,packet.size(),packet.begin());
    NtpHeader header{};
    NtpEstimate estimate{};
    if (!ntp_verify(packet,id_,key_,header) ||
        !estimate_ntp_response(header,window,estimate)) return false;
    out={authority_,sequence_,estimate.epoch_ms,estimate.captured_ms,
         estimate.uncertainty_ms,true};
    return true;
}
void NtpSession::cancel(std::uint64_t now) {
    if (advance(now)) {pending_=false; origin_={};}
}
}
