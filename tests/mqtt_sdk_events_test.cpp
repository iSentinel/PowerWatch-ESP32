#include "mqtt_sdk_events.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::ha;
namespace {
struct Fixture {
    MqttEvents queue{7};
    esp_mqtt_event_t event{};
    esp_mqtt_client_handle_t client=reinterpret_cast<esp_mqtt_client_handle_t>(&event);
    MqttSdkEvents context{client,queue};
    Fixture() {
        event.client=client;
        event.protocol_ver=MQTT_PROTOCOL_V_3_1_1;
    }
    void send(esp_mqtt_event_id_t id) {
        event.event_id=id;
        MqttSdkEvents::callback(&context,"MQTT_EVENTS",id,&event);
    }
    void connect() { send(MQTT_EVENT_BEFORE_CONNECT); send(MQTT_EVENT_CONNECTED); }
};
void connection_faults() {
    for(unsigned fault=0;fault<7;++fault) {
        Fixture f;
        switch(fault) {
        case 0:f.send(MQTT_EVENT_CONNECTED); break;
        case 1:f.send(MQTT_EVENT_BEFORE_CONNECT); f.send(MQTT_EVENT_BEFORE_CONNECT); break;
        case 2:f.send(MQTT_EVENT_BEFORE_CONNECT); f.event.session_present=1;
            f.send(MQTT_EVENT_CONNECTED); break;
        case 3:f.event.protocol_ver=MQTT_PROTOCOL_V_5; f.send(MQTT_EVENT_BEFORE_CONNECT); break;
        case 4:f.event.client=nullptr; f.send(MQTT_EVENT_BEFORE_CONNECT); break;
        case 5:MqttSdkEvents::callback(&f.context,"OTHER",0,&f.event); break;
        case 6:MqttSdkEvents::callback(&f.context,"MQTT_EVENTS",0,nullptr); break;
        }
        assert(f.queue.rejected());
    }
}
void publication_faults() {
    for(auto kind:{MQTT_EVENT_ERROR,MQTT_EVENT_DISCONNECTED,MQTT_EVENT_SUBSCRIBED,
                   MQTT_EVENT_UNSUBSCRIBED,MQTT_EVENT_DATA,MQTT_EVENT_DELETED,
                   MQTT_USER_EVENT,MQTT_EVENT_CONNECTED,MQTT_EVENT_BEFORE_CONNECT}) {
        Fixture f; f.connect();
        assert(!f.queue.rejected());
        f.send(kind);
        MqttEvent out{};
        assert(f.queue.take(out)==EventRead::rejected);
    }
    Fixture early; early.event.msg_id=1; early.send(MQTT_EVENT_PUBLISHED);
    assert(early.queue.rejected());
    Fixture mismatch; mismatch.event.event_id=MQTT_EVENT_PUBLISHED;
    MqttSdkEvents::callback(&mismatch.context,"MQTT_EVENTS",MQTT_EVENT_CONNECTED,&mismatch.event);
    assert(mismatch.queue.rejected());
    for(int id:{0,-1,65536}) {
        Fixture f; f.connect(); f.event.msg_id=id; f.send(MQTT_EVENT_PUBLISHED);
        assert(f.queue.rejected());
    }
}
}
int main() {
    assert(offline_sdk_event_smoke());
    connection_faults(); publication_faults();
    std::puts("ESP-MQTT event adapter: PASS (synthetic SDK structs, clean session, identity, terminal faults)");
}
