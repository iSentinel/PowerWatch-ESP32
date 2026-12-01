#include "ha_qa_smoke.hpp"

namespace powerwatch::ha {
namespace {
constexpr ConnectionAdmission synthetic{true,true,true,true,true};
bool simulated_ack(HaQaWorkspace& w,PublicationTicket ticket,std::uint64_t now) {
    // Deliberately distinct packet IDs and internal ordinals.
    const auto packet=65523+static_cast<int>(ticket.ordinal);
    // Simulate callback delivery before the enqueue return is bound.
    if(!w.events.submit({w.owner.generation(),MqttEventKind::published,packet}) ||
       !w.confirmations.bind(ticket,packet)) return false;
    MqttEvent event{};
    PublicationTicket confirmed{};
    return w.events.take(event)==EventRead::ready &&
        event.kind==MqttEventKind::published &&
        w.confirmations.confirm(event.generation,event.packet_id,confirmed) &&
        !w.events.rejected() &&
        w.owner.acknowledge(synthetic,confirmed,now,true);
}
}
bool offline_ha_smoke(HaQaWorkspace& w) {
    constexpr std::string_view id="1234567890abcdef";
    PublicationTicket ticket{};
    w.sample={};
    w.sample.network=true;
    w.sample.uptime_ms=1000;
    w.sample.voltage={2302,0,management::no_voltage};
    if(!w.owner.configure(id) || !w.owner.reserve(synthetic,1000)) return false;
    MqttEvent connected{};
    if(!w.events.submit({w.owner.generation(),MqttEventKind::connected,0}) ||
       w.events.take(connected)!=EventRead::ready ||
       connected.kind!=MqttEventKind::connected) return false;
    for(unsigned i=0;i<startup_items;++i) {
        if(!w.owner.next(synthetic,w.sample,1000,w.confirmations.remaining_ids(),ticket,w.message) ||
           ticket.ordinal!=i+1 ||
           !simulated_ack(w,ticket,1000)) return false;
    }
    if(w.owner.state()!=ConnectionState::online ||
       w.owner.next(synthetic,w.sample,5999,w.confirmations.remaining_ids(),ticket,w.message)) return false;
    w.sample.uptime_ms=6000;
    constexpr std::string_view values[]{"230.2","0.0","None"};
    for(unsigned i=0;i<3;++i) {
        if(!w.owner.next(synthetic,w.sample,6000,w.confirmations.remaining_ids(),ticket,w.message) ||
           ticket.ordinal!=startup_items+i+1 || w.message.retain ||
           std::string_view(w.message.payload.data())!=values[i] ||
           !simulated_ack(w,ticket,6000)) return false;
    }
    if(w.confirmations.remaining_ids()!=1 ||
       !w.owner.next(synthetic,w.sample,6000,w.confirmations.remaining_ids(),ticket,w.message) ||
       ticket.ordinal!=12 || !w.message.retain ||
       std::string_view(w.message.payload.data())!="offline" ||
       !simulated_ack(w,ticket,6000) || !w.confirmations.exhausted() ||
       !w.owner.offline_confirmed() || w.owner.state()!=ConnectionState::cleanup)
        return false;
    w.events.cancel();
    w.confirmations.cancel();
    w.owner.disconnected();
    return w.owner.retired(true) && w.owner.state()==ConnectionState::idle;
}
}
