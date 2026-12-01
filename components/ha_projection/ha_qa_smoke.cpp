#include "ha_qa_smoke.hpp"
#include "mqtt_dispatch.hpp"
#include "mqtt_retirement.hpp"

namespace powerwatch::ha {
namespace {
constexpr ConnectionAdmission synthetic{true,true,true,true,true};
bool simulated_ack(HaQaWorkspace& w,MqttDispatch& dispatch,
                   PublicationTicket ticket,std::uint64_t now) {
    const auto packet=65523+static_cast<int>(ticket.ordinal);
    // Simulate callback delivery before enqueue return.
    return w.events.submit({w.owner.generation(),MqttEventKind::published,packet}) &&
        dispatch.pump(synthetic,now)==DispatchResult::waiting &&
        dispatch.bind(synthetic,now,packet) &&
        dispatch.pump(synthetic,now)==DispatchResult::acknowledged;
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
    MqttDispatch dispatch(w.owner,w.confirmations,w.events);
    if(!w.events.submit({w.owner.generation(),MqttEventKind::connected,0}) ||
       dispatch.pump(synthetic,1000)!=DispatchResult::connected) return false;
    for(unsigned i=0;i<startup_items;++i) {
        if(!dispatch.next(synthetic,w.sample,1000,ticket,w.message) ||
           ticket.ordinal!=i+1 ||
           !simulated_ack(w,dispatch,ticket,1000)) return false;
    }
    if(w.owner.state()!=ConnectionState::online ||
       dispatch.next(synthetic,w.sample,5999,ticket,w.message)) return false;
    w.sample.uptime_ms=6000;
    constexpr std::string_view values[]{"230.2","0.0","None"};
    for(unsigned i=0;i<3;++i) {
        if(!dispatch.next(synthetic,w.sample,6000,ticket,w.message) ||
           ticket.ordinal!=startup_items+i+1 || w.message.retain ||
           std::string_view(w.message.payload.data())!=values[i] ||
           !simulated_ack(w,dispatch,ticket,6000)) return false;
    }
    if(w.confirmations.remaining_ids()!=1 ||
       !dispatch.next(synthetic,w.sample,6000,ticket,w.message) ||
       ticket.ordinal!=12 || !w.message.retain ||
       std::string_view(w.message.payload.data())!="offline" ||
       !simulated_ack(w,dispatch,ticket,6000) || !w.confirmations.exhausted() ||
       !w.owner.offline_confirmed() || w.owner.state()!=ConnectionState::cleanup)
        return false;
    w.events.cancel();
    w.confirmations.cancel();
    w.owner.disconnected();
    MqttRetirement retirement(w.owner);
    for(unsigned i=0;i<=static_cast<unsigned>(RetirementStep::destroyed);++i)
        if(!retirement.observe(w.owner.generation(),static_cast<RetirementStep>(i),true))
            return false;
    return retirement.state()==RetirementState::complete &&
        w.owner.state()==ConnectionState::idle;
}
}
