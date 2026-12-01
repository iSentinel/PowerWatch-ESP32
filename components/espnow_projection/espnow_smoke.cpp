#include "espnow_smoke.hpp"
#include "espnow_receiver.hpp"

namespace powerwatch::espnow {
bool offline_voltage_smoke() {
    constexpr PeerBinding binding{1,2,3,4};
    constexpr ReceiveAdmission gate{binding,true,true,true,true};
    management::DeviceStatus status{};
    status.network=true;
    status.uptime_ms=1000;
    status.voltage={2302,0,management::no_voltage};
    VoltageFrame frame{};
    VoltageReceiver receiver(binding);
    ReceivedVoltage received{};
    if(!project(1,2,1,status,1000,frame) ||
       !receiver.accept(gate,frame,1000,1000) ||
       !receiver.read(gate,1000,received) ||
       received.record.voltage!=status.voltage) return false;
    if(receiver.accept(gate,frame,5000,5000) ||
       !receiver.read(gate,5999,received) ||
       receiver.read(gate,6000,received)) return false;
    status.uptime_ms=6000;
    if(!project(1,2,2,status,6000,frame) ||
       !receiver.accept(gate,frame,6000,6000)) return false;
    receiver.revoke();
    return !receiver.read(gate,6000,received) && receiver.locked();
}
}
