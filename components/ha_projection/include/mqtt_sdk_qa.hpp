#pragma once
#include "mqtt_sdk_events.hpp"
#include <optional>

namespace powerwatch::ha {
// Synthetic configuration, NOT a provisioned broker profile.
// The client is never started, and no MQTT messages are published.
esp_mqtt_client_config_t offline_mqtt_config();
enum class MqttQaResult { ready, complete, init_failed, register_failed,
    outbox_not_empty, unregister_failed, destroy_failed, unexpected_event };

// Caller provides persistent storage. A failed destroy retains the handle
// and callback context. A terminal result never permits another cycle.
class MqttQaWorkspace {
public:
    static constexpr unsigned cycles=100;
    MqttQaWorkspace()=default;
    MqttQaWorkspace(const MqttQaWorkspace&)=delete;
    MqttQaWorkspace& operator=(const MqttQaWorkspace&)=delete;
    unsigned completed() const { return completed_; }
    MqttQaResult result() const { return result_; }
private:
    friend MqttQaResult offline_mqtt_client_smoke(MqttQaWorkspace&);
    esp_mqtt_client_handle_t client_=nullptr;
    std::optional<MqttEvents> mailbox_;
    std::optional<MqttSdkEvents> context_;
    unsigned completed_=0;
    MqttQaResult result_=MqttQaResult::ready;
};
static_assert(sizeof(MqttQaWorkspace)<=512);
// Execute one unstarted client cycle, never retry a failed operation.
MqttQaResult offline_mqtt_client_smoke(MqttQaWorkspace& workspace);
}
