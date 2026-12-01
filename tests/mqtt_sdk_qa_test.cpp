#include "mqtt_sdk_qa.hpp"
#include "esp_crt_bundle.h"
#include <cassert>
#include <cstdio>
#include <string_view>
#include <vector>
using namespace powerwatch::ha;
struct esp_mqtt_client {};
namespace {
esp_mqtt_client fake;
unsigned fault=0;
std::vector<int> calls;
void verify(const esp_mqtt_client_config_t& c) {
    assert(std::string_view(c.broker.address.hostname)=="powerwatch.invalid");
    assert(c.broker.address.transport==MQTT_TRANSPORT_OVER_SSL &&
           c.broker.address.port==8883);
    assert(c.broker.verification.crt_bundle_attach==esp_crt_bundle_attach &&
           !c.broker.verification.skip_cert_common_name_check);
    assert(std::string_view(c.credentials.client_id)=="powerwatch_1234567890abcdef");
    assert(c.session.protocol_ver==MQTT_PROTOCOL_V_3_1_1 &&
           !c.session.disable_clean_session && c.session.keepalive==30);
    const auto& will=c.session.last_will;
    assert(std::string_view(will.topic)=="powerwatch/1234567890abcdef/availability");
    assert(std::string_view(will.msg)=="offline" && will.msg_len==7 &&
           will.qos==1 && will.retain==1);
    assert(c.network.disable_auto_reconnect && c.network.timeout_ms==1000);
    assert(c.buffer.size==1024 && c.buffer.out_size==1024 && c.outbox.limit==2048);
}
}
esp_err_t esp_crt_bundle_attach(void*) { return ESP_OK; }
esp_mqtt_client_handle_t esp_mqtt_client_init(const esp_mqtt_client_config_t* c) {
    calls.push_back(1); assert(c); verify(*c);
    return fault==1?nullptr:&fake;
}
esp_err_t esp_mqtt_client_register_event(esp_mqtt_client_handle_t c,esp_mqtt_event_id_t id,
                                         esp_event_handler_t cb,void* context) {
    calls.push_back(2);
    assert(c==&fake && id==MQTT_EVENT_ANY && cb==&MqttSdkEvents::callback && context);
    return fault==2?ESP_FAIL:ESP_OK;
}
int esp_mqtt_client_get_outbox_size(esp_mqtt_client_handle_t c) {
    calls.push_back(3); assert(c==&fake);
    return fault==3?1:0;
}
esp_err_t esp_mqtt_client_unregister_event(esp_mqtt_client_handle_t c,esp_mqtt_event_id_t id,
                                           esp_event_handler_t cb) {
    calls.push_back(4);
    assert(c==&fake && id==MQTT_EVENT_ANY && cb==&MqttSdkEvents::callback);
    return fault==4?ESP_FAIL:ESP_OK;
}
esp_err_t esp_mqtt_client_destroy(esp_mqtt_client_handle_t c) {
    calls.push_back(5); assert(c==&fake);
    return fault==5?ESP_FAIL:ESP_OK;
}
int main() {
    for(fault=0;fault<=5;++fault) {
        calls.clear();
        assert(offline_mqtt_client_smoke()==(fault==0));
        if(fault==1) assert((calls==std::vector<int>{1}));
        else if(fault==2) assert((calls==std::vector<int>{1,2,3,5}));
        else assert((calls==std::vector<int>{1,2,3,4,5}));
    }
    std::puts("Unstarted MQTT SDK client: PASS (configuration and five mocked lifecycle faults)");
}
