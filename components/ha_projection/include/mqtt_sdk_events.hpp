#pragma once
#include "mqtt_events.hpp"
#include "mqtt_client.h"

namespace powerwatch::ha {
// Callback context for one exclusive client. The SDK owner must keep
// this object and its mailbox alive through confirmed callback retirement.
// All callbacks must be serialized in task context.
class MqttSdkEvents {
public:
    MqttSdkEvents(esp_mqtt_client_handle_t client,MqttEvents& mailbox)
        :client_(client),mailbox_(mailbox) {}
    MqttSdkEvents(const MqttSdkEvents&)=delete;
    MqttSdkEvents& operator=(const MqttSdkEvents&)=delete;
    static void callback(void* context,esp_event_base_t base,
                         std::int32_t id,void* data);
private:
    void receive(esp_event_base_t base,std::int32_t id,const esp_mqtt_event_t* event);
    const esp_mqtt_client_handle_t client_;
    MqttEvents& mailbox_;
    bool before_=false,connected_=false;
};
// Synthetic event structures only; no SDK client allocation or registration.
bool offline_sdk_event_smoke();
}
