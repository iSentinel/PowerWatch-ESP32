#include "espnow_receiver.hpp"

namespace powerwatch::espnow {
bool VoltageReceiver::admitted(ReceiveAdmission gate,std::uint64_t now) {
    const auto& b=gate.binding;
    if(locked_ || now<last_now_ || !expected_.source || !expected_.boot ||
       !expected_.peer || !expected_.revision || !gate.enabled ||
       !gate.peer_verified || !gate.encrypted_unicast || !gate.session_qualified ||
       b.source!=expected_.source || b.boot!=expected_.boot ||
       b.peer!=expected_.peer || b.revision!=expected_.revision) {
        revoke(); return false;
    }
    last_now_=now;
    return true;
}
bool VoltageReceiver::accept(ReceiveAdmission gate,const VoltageFrame& frame,
                             std::uint64_t received_ms,std::uint64_t now) {
    if(!admitted(gate,now)) return false;
    VoltageRecord r{};
    if(received_ms>now || now-received_ms>max_queue_age_ms ||
       received_ms<last_received_ || !decode(frame.data(),frame.size(),r) ||
       r.source!=expected_.source || r.boot!=expected_.boot ||
       r.sequence<=highest_) return false;
    highest_=r.sequence;
    last_received_=received_ms;
    sample_={r,received_ms};
    return true;
}
bool VoltageReceiver::read(ReceiveAdmission gate,std::uint64_t now,
                           ReceivedVoltage& out) {
    out={};
    if(!admitted(gate,now) || !sample_.record.sequence ||
       now<sample_.received_ms || now-sample_.received_ms>=display_age_ms)
        return false;
    out=sample_;
    return true;
}
}
