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
unsigned fault=0,cycle=0,fail_cycle=1;
esp_event_handler_t saved_cb=nullptr;
void* saved_context=nullptr;
unsigned active_fault() { return cycle==fail_cycle?fault:0; }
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
    calls.push_back(1); ++cycle; assert(c); verify(*c);
    return active_fault()==1?nullptr:&fake;
}
esp_err_t esp_mqtt_client_register_event(esp_mqtt_client_handle_t c,esp_mqtt_event_id_t id,
                                         esp_event_handler_t cb,void* context) {
    calls.push_back(2);
    assert(c==&fake && id==MQTT_EVENT_ANY && cb==&MqttSdkEvents::callback && context);
    saved_cb=cb; saved_context=context;
    if(active_fault()==6) {
        esp_mqtt_event_t event{};
        event.client=c; event.protocol_ver=MQTT_PROTOCOL_V_3_1_1;
        event.event_id=MQTT_EVENT_BEFORE_CONNECT;
        cb(context,"MQTT_EVENTS",event.event_id,&event);
        event.event_id=MQTT_EVENT_CONNECTED;
        cb(context,"MQTT_EVENTS",event.event_id,&event);
    }
    return active_fault()==2?ESP_FAIL:ESP_OK;
}
int esp_mqtt_client_get_outbox_size(esp_mqtt_client_handle_t c) {
    calls.push_back(3); assert(c==&fake);
    return active_fault()==3?1:0;
}
esp_err_t esp_mqtt_client_unregister_event(esp_mqtt_client_handle_t c,esp_mqtt_event_id_t id,
                                           esp_event_handler_t cb) {
    calls.push_back(4);
    assert(c==&fake && id==MQTT_EVENT_ANY && cb==&MqttSdkEvents::callback);
    return active_fault()==4?ESP_FAIL:ESP_OK;
}
esp_err_t esp_mqtt_client_destroy(esp_mqtt_client_handle_t c) {
    calls.push_back(5); assert(c==&fake);
    return active_fault()==5?ESP_FAIL:ESP_OK;
}
namespace {
void reset(unsigned f,unsigned at) {
    fault=f; fail_cycle=at; cycle=0; calls.clear();
    saved_cb=nullptr; saved_context=nullptr;
}
void repeated_success() {
    reset(0,1);
    MqttQaWorkspace w;
    for(unsigned i=1;i<=MqttQaWorkspace::cycles;++i) {
        const auto expected=i==MqttQaWorkspace::cycles?
            MqttQaResult::complete:MqttQaResult::ready;
        assert(offline_mqtt_client_smoke(w)==expected);
        assert(w.completed()==i && cycle==i);
        assert((calls==std::vector<int>{1,2,3,4,5}));
        calls.clear();
    }
    assert(offline_mqtt_client_smoke(w)==MqttQaResult::complete && calls.empty());
}
void failure_at(unsigned at) {
    constexpr MqttQaResult expected[]{MqttQaResult::ready,MqttQaResult::init_failed,
        MqttQaResult::register_failed,MqttQaResult::outbox_not_empty,
        MqttQaResult::unregister_failed,MqttQaResult::destroy_failed,
        MqttQaResult::unexpected_event};
    for(unsigned f=1;f<=6;++f) {
        reset(f,at);
        MqttQaWorkspace w;
        for(unsigned i=1;i<at;++i) {
            assert(offline_mqtt_client_smoke(w)==MqttQaResult::ready);
            calls.clear();
        }
        assert(offline_mqtt_client_smoke(w)==expected[f] && w.completed()==at-1);
        if(f==1) assert((calls==std::vector<int>{1}));
        else if(f==2) assert((calls==std::vector<int>{1,2,3,5}));
        else assert((calls==std::vector<int>{1,2,3,4,5}));
        calls.clear();
        assert(offline_mqtt_client_smoke(w)==expected[f] && calls.empty());
        if(f==5) {
            // Test retained callback storage after a failed mock destroy.
            assert(saved_cb && saved_context);
            esp_mqtt_event_t event{};
            event.client=&fake; event.protocol_ver=MQTT_PROTOCOL_V_3_1_1;
            event.event_id=MQTT_EVENT_ERROR;
            saved_cb(saved_context,"MQTT_EVENTS",event.event_id,&event);
        }
        assert(cycle==at);
    }
}
}
int main() {
    repeated_success(); failure_at(1); failure_at(50); failure_at(100);
    std::printf("Unstarted MQTT SDK client: PASS (100 mock cycles, 18 terminal fault cases, workspace=%zu bytes)\n",
                sizeof(MqttQaWorkspace));
}
