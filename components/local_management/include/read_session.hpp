#pragma once
#include "read_route.hpp"

namespace powerwatch::management {
// Trusted adapter evidence only. Never derive these fields from HTTP
// headers, cookies, query parameters or unverified certificate names.
struct PeerEvidence {
    std::uint64_t connection=0,principal=0,policy_revision=0;
    bool enabled=false,local_peer=false,tls_verified=false,reader_role=false;
};
class ReadSession {
public:
    static constexpr std::uint64_t lifetime_ms=5000;
    ReadSession()=default;
    ReadSession(const ReadSession&)=delete;
    ReadSession& operator=(const ReadSession&)=delete;
    bool begin(PeerEvidence peer,std::uint64_t now);
    // A single request per connection. Repeated claims retire the session.
    bool receive_allowed(PeerEvidence peer,std::uint64_t now);
    ReadAdmission claim(PeerEvidence peer,std::uint64_t now);
    // Revalidate before each response write; caller owns the actual TLS
    // connection and must close it on denial or after one response.
    bool send_allowed(PeerEvidence peer,std::uint64_t now);
    void close() { phase_=Phase::closed; }
private:
    enum class Phase { fresh, ready, claimed, closed };
    bool matches(PeerEvidence peer,std::uint64_t now);
    PeerEvidence bound_{};
    std::uint64_t started_=0,last_=0;
    Phase phase_=Phase::fresh;
};
}
