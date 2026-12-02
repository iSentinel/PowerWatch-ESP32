#pragma once
#include "ntp_response.hpp"
#include "external_time_sample.hpp"
#include "icmp_packet.hpp"

namespace powerwatch {
// Synchronous, single-owner RFC8573 candidate. Callers must separately
// qualify key provision, entropy, socket peer, current LAN and timestamps.
class NtpSession {
public:
    NtpSession(TimeAuthority authority,const IPv4& server,std::uint32_t key_id,
               const NtpKey& key,std::uint64_t random_base,bool opt_in=false);
    ~NtpSession();
    NtpSession(const NtpSession&)=delete;
    NtpSession& operator=(const NtpSession&)=delete;
    bool begin(std::uint64_t now,bool admitted,NtpAuthenticatedPacket& out);
    bool accept(const std::uint8_t* bytes,std::size_t size,const IPv4& peer,
                std::uint16_t port,std::uint64_t now,bool admitted,ExternalTimeSample& out);
    void cancel(std::uint64_t now);
    bool pending() const { return pending_; }
    bool locked() const { return locked_; }
    static constexpr std::uint64_t interval_ms=60000;
private:
    bool advance(std::uint64_t now);
    TimeAuthority authority_{};
    IPv4 server_{};
    std::uint32_t id_=0;
    NtpKey key_{};
    std::uint64_t base_=0,sequence_=0,last_=0,sent_=0;
    NtpOrigin origin_{};
    bool enabled_=false,seen_=false,pending_=false,locked_=false;
};
}
