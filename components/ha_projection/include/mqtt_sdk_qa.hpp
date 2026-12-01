#pragma once
#include "mqtt_sdk_events.hpp"

namespace powerwatch::ha {
// Synthetic configuration, NOT a provisioned broker profile.
// The client is never started, and no MQTT messages are published.
esp_mqtt_client_config_t offline_mqtt_config();
bool offline_mqtt_client_smoke();
}
