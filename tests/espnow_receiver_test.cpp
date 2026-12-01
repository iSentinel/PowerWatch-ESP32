#include "espnow_receiver.hpp"
#include "espnow_smoke.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch::espnow;
using powerwatch::management::no_voltage;
namespace {
constexpr PeerBinding binding{1,2,3,4};
constexpr ReceiveAdmission yes{binding,true,true,true,true};
VoltageFrame packet(std::uint64_t seq,std::uint64_t source=1,std::uint64_t boot=2) {
    VoltageFrame f{};
    assert(encode({source,boot,seq,{2302,0,no_voltage}},f));
    return f;
}
void sequence_and_age() {
    VoltageReceiver r(binding);
    ReceivedVoltage out{};
    assert(!r.read(yes,1000,out) && !out.record.source);
    assert(r.accept(yes,packet(5),1000,2000));
    assert(r.read(yes,2000,out) && out.record.sequence==5);
    assert(out.record.voltage[1]==0 && out.record.voltage[2]==no_voltage);
    assert(!r.accept(yes,packet(5),3000,3000));
    assert(!r.accept(yes,packet(4),4000,4000));
    assert(r.read(yes,5999,out) && out.received_ms==1000);
    assert(!r.read(yes,6000,out) && !out.record.sequence);
    assert(!r.accept(yes,packet(5),6000,6000));
    assert(r.accept(yes,packet(8),6000,6000));
    assert(r.read(yes,6000,out) && out.record.sequence==8);
}
void invalid_frames() {
    VoltageReceiver r(binding);
    assert(r.accept(yes,packet(1),1000,1000));
    assert(!r.accept(yes,packet(2,9),1000,1000));
    assert(!r.accept(yes,packet(2,1,9),1000,1000));
    auto bad=packet(2); bad[39]=1;
    assert(!r.accept(yes,bad,1000,1000));
    assert(!r.accept(yes,packet(2),1001,1000));
    assert(!r.accept(yes,packet(2),999,1000));
    assert(!r.accept(yes,packet(2),1000,2001));
    assert(r.accept(yes,packet(2),2001,2001));
    const auto max=std::numeric_limits<std::uint64_t>::max();
    assert(r.accept(yes,packet(max),2001,2001));
    assert(!r.accept(yes,packet(1),2001,2001));
}
void admission_faults() {
    for(unsigned fault=0;fault<8;++fault) {
        VoltageReceiver r(binding);
        assert(r.accept(yes,packet(1),1000,1000));
        auto gate=yes;
        switch(fault) {
        case 0:gate.enabled=false;break;
        case 1:gate.peer_verified=false;break;
        case 2:gate.encrypted_unicast=false;break;
        case 3:gate.session_qualified=false;break;
        case 4:++gate.binding.source;break;
        case 5:++gate.binding.boot;break;
        case 6:++gate.binding.peer;break;
        case 7:++gate.binding.revision;break;
        }
        ReceivedVoltage out{};
        assert(!r.read(gate,1000,out) && r.locked());
        assert(!r.accept(yes,packet(2),1000,1000));
        assert(!r.read(yes,1000,out) && !out.record.sequence);
    }
    VoltageReceiver rollback(binding);
    assert(rollback.accept(yes,packet(1),1000,1000));
    ReceivedVoltage out{};
    assert(!rollback.read(yes,999,out) && rollback.locked());
    VoltageReceiver revoked(binding);
    revoked.revoke();
    assert(!revoked.accept(yes,packet(1),1000,1000));
    VoltageReceiver invalid({});
    assert(!invalid.accept(yes,packet(1),1000,1000) && invalid.locked());
}
}
int main() {
    assert(offline_voltage_smoke());
    sequence_and_age(); invalid_frames(); admission_faults();
    std::printf("ESP-NOW receiver: PASS (binding, replay, expiry, queue age, revocation; %zu bytes)\n",
                sizeof(VoltageReceiver));
}
