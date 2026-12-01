#pragma once
#include "ha_connection.hpp"
#include "mqtt_confirmation.hpp"
#include "mqtt_events.hpp"

namespace powerwatch::ha {
enum class DispatchResult { waiting, connected, acknowledged, rejected };

// Single owner; callbacks only submit copied events to the mailbox.
// All references must outlive this dispatcher and remain exclusive to
// the same generation until actual client retirement.
class MqttDispatch {
public:
    MqttDispatch(ConnectionOwner& owner,MqttConfirmation& confirmations,MqttEvents& events)
        :owner_(owner),confirmations_(confirmations),events_(events),
         generation_(owner.generation()) {}
    MqttDispatch(const MqttDispatch&)=delete;
    MqttDispatch& operator=(const MqttDispatch&)=delete;
    DispatchResult pump(ConnectionAdmission gate,std::uint64_t now);
    bool next(ConnectionAdmission gate,const management::DeviceStatus& status,
              std::uint64_t now,PublicationTicket& ticket,Message& out);
    bool bind(ConnectionAdmission gate,std::uint64_t now,int packet_id);
    void cancel();
private:
    bool valid(ConnectionAdmission gate,std::uint64_t now);
    ConnectionOwner& owner_;
    MqttConfirmation& confirmations_;
    MqttEvents& events_;
    const std::uint64_t generation_;
    PublicationTicket ticket_{};
    bool connected_=false,bound_=false,stopped_=false;
};
}
