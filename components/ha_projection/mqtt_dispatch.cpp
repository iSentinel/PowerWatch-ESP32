#include "mqtt_dispatch.hpp"

namespace powerwatch::ha {
void MqttDispatch::cancel() {
    if(stopped_) return;
    stopped_=true;
    ticket_={};
    events_.cancel();
    confirmations_.cancel();
    if(owner_.generation()==generation_) owner_.disconnected();
}
bool MqttDispatch::valid(ConnectionAdmission gate,std::uint64_t now) {
    if(stopped_) return false;
    if(!generation_ || owner_.generation()!=generation_ ||
       confirmations_.generation()!=generation_ || events_.generation()!=generation_ ||
       events_.rejected() || confirmations_.rejected() || !owner_.poll(gate,now)) {
        cancel(); return false;
    }
    return true;
}
DispatchResult MqttDispatch::pump(ConnectionAdmission gate,std::uint64_t now) {
    if(!valid(gate,now)) return DispatchResult::rejected;
    // An early event remains queued until the enqueue result is bound.
    if(ticket_.ordinal && !bound_) return DispatchResult::waiting;
    MqttEvent event{};
    const auto result=events_.take(event);
    if(result==EventRead::empty) return DispatchResult::waiting;
    if(result!=EventRead::ready || events_.rejected() || event.generation!=generation_) {
        cancel(); return DispatchResult::rejected;
    }
    if(event.kind==MqttEventKind::connected && !connected_ && !ticket_.ordinal) {
        connected_=true;
        return DispatchResult::connected;
    }
    PublicationTicket confirmed{};
    if(!connected_ || !bound_ || event.kind!=MqttEventKind::published ||
       !confirmations_.confirm(event.generation,event.packet_id,confirmed) ||
       events_.rejected() || !owner_.acknowledge(gate,confirmed,now,true)) {
        cancel(); return DispatchResult::rejected;
    }
    ticket_={};
    bound_=false;
    if(owner_.state()==ConnectionState::cleanup) cancel();
    return DispatchResult::acknowledged;
}
bool MqttDispatch::next(ConnectionAdmission gate,const management::DeviceStatus& status,
                        std::uint64_t now,PublicationTicket& ticket,Message& out) {
    ticket={}; out={};
    if(!valid(gate,now) || ticket_.ordinal) return false;
    if(pump(gate,now)==DispatchResult::rejected || !connected_) return false;
    if(!owner_.next(gate,status,now,confirmations_.remaining_ids(),ticket_,out)) {
        if(owner_.state()==ConnectionState::cleanup) cancel();
        return false;
    }
    if(events_.rejected()) { out={}; cancel(); return false; }
    ticket=ticket_;
    return true;
}
bool MqttDispatch::bind(ConnectionAdmission gate,std::uint64_t now,int packet_id) {
    if(!valid(gate,now)) return false;
    if(!ticket_.ordinal || bound_ ||
       !confirmations_.bind(ticket_,packet_id) || events_.rejected()) {
        cancel(); return false;
    }
    bound_=true;
    return true;
}
}
