#include "mqtt_sdk_events.hpp"
#include <cstring>

namespace powerwatch::ha {
void MqttSdkEvents::callback(void* context,esp_event_base_t base,
                             std::int32_t id,void* data) {
    if(context)
        static_cast<MqttSdkEvents*>(context)->receive(
            base,id,static_cast<const esp_mqtt_event_t*>(data));
}
void MqttSdkEvents::receive(esp_event_base_t base,std::int32_t id,
                            const esp_mqtt_event_t* event) {
    if(mailbox_.rejected()) return;
    if(!client_ || !base || std::strcmp(base,"MQTT_EVENTS")!=0 ||
       !event || event->client!=client_ || id!=event->event_id ||
       event->protocol_ver!=MQTT_PROTOCOL_V_3_1_1) {
        mailbox_.cancel(); return;
    }
    const auto generation=mailbox_.generation();
    switch(event->event_id) {
    case MQTT_EVENT_BEFORE_CONNECT:
        if(before_ || connected_) mailbox_.cancel();
        else before_=true;
        return;
    case MQTT_EVENT_CONNECTED:
        if(!before_ || connected_ || event->session_present!=0) {
            mailbox_.cancel(); return;
        }
        connected_=mailbox_.submit({generation,MqttEventKind::connected,0});
        return;
    case MQTT_EVENT_PUBLISHED:
        if(!connected_) mailbox_.cancel();
        else mailbox_.submit({generation,MqttEventKind::published,event->msg_id});
        return;
    default:
        mailbox_.cancel();
        return;
    }
}
bool offline_sdk_event_smoke() {
    MqttEvents mailbox(1);
    esp_mqtt_event_t event{};
    // Opaque sentinel is compared only, never dereferenced or passed to SDK.
    event.client=reinterpret_cast<esp_mqtt_client_handle_t>(&event);
    event.protocol_ver=MQTT_PROTOCOL_V_3_1_1;
    MqttSdkEvents context(event.client,mailbox);
    esp_event_handler_t handler=&MqttSdkEvents::callback;
    event.event_id=MQTT_EVENT_BEFORE_CONNECT;
    handler(&context,"MQTT_EVENTS",event.event_id,&event);
    event.event_id=MQTT_EVENT_CONNECTED;
    handler(&context,"MQTT_EVENTS",event.event_id,&event);
    event.event_id=MQTT_EVENT_PUBLISHED; event.msg_id=42;
    handler(&context,"MQTT_EVENTS",event.event_id,&event);
    MqttEvent out{};
    return mailbox.take(out)==EventRead::ready && out.kind==MqttEventKind::connected &&
        mailbox.take(out)==EventRead::ready && out.kind==MqttEventKind::published &&
        out.generation==1 && out.packet_id==42 && mailbox.take(out)==EventRead::empty;
}
}
