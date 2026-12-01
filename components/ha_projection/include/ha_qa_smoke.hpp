#pragma once
#include "ha_connection.hpp"
#include "mqtt_confirmation.hpp"
#include "mqtt_events.hpp"

namespace powerwatch::ha {
// Diagnostic-only workspace; caller supplies fresh storage once per probe.
struct HaQaWorkspace {
    ConnectionOwner owner;
    MqttConfirmation confirmations{1};
    MqttEvents events{1};
    Message message;
    management::DeviceStatus sample;
};
static_assert(sizeof(HaQaWorkspace)<=2048,"HA QA workspace exceeds static budget");
bool offline_ha_smoke(HaQaWorkspace& workspace);
}
