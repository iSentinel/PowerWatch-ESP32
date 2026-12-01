#pragma once
#include "ha_startup.hpp"

namespace powerwatch::ha {
// Offline mapping for an exclusive incremental-ID client lifetime. Owner must
// serialize enqueue return and queued callbacks, and retire actual client
// and outbox before constructing a new mapper. No SDK or socket calls.
class MqttConfirmation {
public:
    static constexpr unsigned max_publications=65535;
    explicit MqttConfirmation(std::uint64_t generation):generation_(generation) {}
    MqttConfirmation(const MqttConfirmation&)=delete;
    MqttConfirmation& operator=(const MqttConfirmation&)=delete;
    bool bind(PublicationTicket ticket,int packet_id);
    bool confirm(std::uint64_t generation,int packet_id,PublicationTicket& out);
    void cancel() { rejected_=true; pending_={}; }
    std::uint64_t generation() const { return generation_; }
    bool rejected() const { return rejected_; }
    unsigned remaining_ids() const { return max_publications-last_id_; }
    bool exhausted() const { return !remaining_ids() && !pending_.ordinal; }
private:
    bool reject() { cancel(); return false; }
    const std::uint64_t generation_;
    PublicationTicket pending_{};
    unsigned used_=0,last_id_=0;
    bool rejected_=false;
};
static_assert(sizeof(MqttConfirmation)<=64,"MQTT confirmation history exceeds budget");
}
