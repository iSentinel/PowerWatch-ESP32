#include "read_session.hpp"

namespace powerwatch::management {
namespace {
bool qualified(PeerEvidence p) {
    return p.connection && p.principal && p.policy_revision &&
        p.enabled && p.local_peer && p.tls_verified && p.reader_role;
}
}
bool ReadSession::begin(PeerEvidence peer,std::uint64_t now) {
    if(phase_!=Phase::fresh || !qualified(peer)) {
        close(); return false;
    }
    bound_=peer; started_=last_=now; phase_=Phase::ready;
    return true;
}
bool ReadSession::matches(PeerEvidence p,std::uint64_t now) {
    if(!qualified(p) || p.connection!=bound_.connection ||
       p.principal!=bound_.principal || p.policy_revision!=bound_.policy_revision ||
       now<last_ || now-started_>=lifetime_ms) {
        close(); return false;
    }
    last_=now;
    return true;
}
bool ReadSession::receive_allowed(PeerEvidence peer,std::uint64_t now) {
    if(phase_!=Phase::ready || !matches(peer,now)) {
        close(); return false;
    }
    return true;
}
ReadAdmission ReadSession::claim(PeerEvidence peer,std::uint64_t now) {
    if(phase_!=Phase::ready || !matches(peer,now)) {
        close(); return {};
    }
    phase_=Phase::claimed;
    return {true,true,true,true};
}
bool ReadSession::send_allowed(PeerEvidence peer,std::uint64_t now) {
    if(phase_!=Phase::claimed || !matches(peer,now)) {
        close(); return false;
    }
    return true;
}
}
