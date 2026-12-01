#include "mqtt_sdk_qa.hpp"
#include "esp_crt_bundle.h"

namespace powerwatch::ha {
esp_mqtt_client_config_t offline_mqtt_config() {
    esp_mqtt_client_config_t config{};
    config.broker.address.hostname="powerwatch.invalid";
    config.broker.address.transport=MQTT_TRANSPORT_OVER_SSL;
    config.broker.address.port=8883;
    config.broker.verification.crt_bundle_attach=esp_crt_bundle_attach;
    config.broker.verification.skip_cert_common_name_check=false;
    config.credentials.client_id="powerwatch_1234567890abcdef";
    config.session.protocol_ver=MQTT_PROTOCOL_V_3_1_1;
    config.session.disable_clean_session=false;
    config.session.last_will.topic="powerwatch/1234567890abcdef/availability";
    config.session.last_will.msg="offline";
    config.session.last_will.msg_len=7;
    config.session.last_will.qos=1;
    config.session.last_will.retain=1;
    config.session.keepalive=30;
    config.network.disable_auto_reconnect=true;
    config.network.timeout_ms=1000;
    config.buffer.size=1024;
    config.buffer.out_size=1024;
    config.outbox.limit=2048;
    return config;
}
MqttQaResult offline_mqtt_client_smoke(MqttQaWorkspace& w) {
    if(w.result_!=MqttQaResult::ready) return w.result_;
    const auto config=offline_mqtt_config();
    w.client_=esp_mqtt_client_init(&config);
    if(!w.client_) return w.result_=MqttQaResult::init_failed;
    w.mailbox_.emplace(w.completed_+1);
    w.context_.emplace(w.client_,*w.mailbox_);
    const bool registered=esp_mqtt_client_register_event(
        w.client_,MQTT_EVENT_ANY,&MqttSdkEvents::callback,&*w.context_)==ESP_OK;
    const bool empty=esp_mqtt_client_get_outbox_size(w.client_)==0;
    const bool unregistered=registered &&
        esp_mqtt_client_unregister_event(w.client_,MQTT_EVENT_ANY,
            &MqttSdkEvents::callback)==ESP_OK;
    // Never started: private SDK event loop has no task.
    // Failed destroy keeps the callback context and handle alive.
    if(esp_mqtt_client_destroy(w.client_)!=ESP_OK)
        return w.result_=MqttQaResult::destroy_failed;
    w.client_=nullptr;
    MqttEvent unexpected{};
    const bool quiet=w.mailbox_->take(unexpected)==EventRead::empty;
    w.context_.reset();
    w.mailbox_.reset();
    if(!registered) return w.result_=MqttQaResult::register_failed;
    if(!empty) return w.result_=MqttQaResult::outbox_not_empty;
    if(!unregistered) return w.result_=MqttQaResult::unregister_failed;
    if(!quiet) return w.result_=MqttQaResult::unexpected_event;
    ++w.completed_;
    if(w.completed_==MqttQaWorkspace::cycles) w.result_=MqttQaResult::complete;
    return w.result_;
}
}
