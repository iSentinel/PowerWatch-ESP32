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
bool offline_mqtt_client_smoke() {
    const auto config=offline_mqtt_config();
    const auto client=esp_mqtt_client_init(&config);
    if(!client) return false;
    MqttEvents mailbox(1);
    MqttSdkEvents context(client,mailbox);
    const bool registered=esp_mqtt_client_register_event(
        client,MQTT_EVENT_ANY,&MqttSdkEvents::callback,&context)==ESP_OK;
    const bool empty=esp_mqtt_client_get_outbox_size(client)==0;
    const bool unregistered=registered &&
        esp_mqtt_client_unregister_event(client,MQTT_EVENT_ANY,
            &MqttSdkEvents::callback)==ESP_OK;
    // This client was never started. Its private SDK event loop has no task.
    // No start, stop, enqueue, publish, or network API is called by this probe.
    const bool destroyed=esp_mqtt_client_destroy(client)==ESP_OK;
    return registered && empty && unregistered && destroyed && !mailbox.rejected();
}
}
