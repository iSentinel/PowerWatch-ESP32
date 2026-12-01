#pragma once
#include "espnow_voltage.hpp"

namespace powerwatch::espnow {
struct PeerBinding {
    std::uint64_t source=0,boot=0,peer=0,revision=0;
};
// Externally qualified evidence, not an authentication mechanism.
struct ReceiveAdmission {
    PeerBinding binding{};
    bool enabled=false,peer_verified=false,encrypted_unicast=false;
    bool session_qualified=false;
};
struct ReceivedVoltage {
    VoltageRecord record{};
    std::uint64_t received_ms=0;
};
class VoltageReceiver {
public:
    static constexpr std::uint64_t max_queue_age_ms=1000;
    static constexpr std::uint64_t display_age_ms=5000;
    explicit VoltageReceiver(PeerBinding expected):expected_(expected) {}
    VoltageReceiver(const VoltageReceiver&)=delete;
    VoltageReceiver& operator=(const VoltageReceiver&)=delete;
    bool accept(ReceiveAdmission gate,const VoltageFrame& frame,
                std::uint64_t received_ms,std::uint64_t now);
    bool read(ReceiveAdmission gate,std::uint64_t now,ReceivedVoltage& out);
    void revoke() { locked_=true; sample_={}; }
    bool locked() const { return locked_; }
private:
    bool admitted(ReceiveAdmission gate,std::uint64_t now);
    const PeerBinding expected_;
    ReceivedVoltage sample_{};
    std::uint64_t last_now_=0,highest_=0,last_received_=0;
    bool locked_=false;
};
static_assert(sizeof(VoltageReceiver)<=160);
}
