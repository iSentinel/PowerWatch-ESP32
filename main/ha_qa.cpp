#include "sdkconfig.h"

#if defined(CONFIG_POWERWATCH_HA_QA) && CONFIG_POWERWATCH_HA_QA
#include "ha_qa_smoke.hpp"
#include "mqtt_sdk_events.hpp"
#include "mqtt_sdk_qa.hpp"
#include "esp_log.h"

namespace {
static powerwatch::ha::HaQaWorkspace workspace;
}
extern "C" bool pw_ha_qa() {
    ESP_LOGI("pw_ha_qa","offline synthetic workspace=%u",
             static_cast<unsigned>(sizeof(workspace)));
    return powerwatch::ha::offline_ha_smoke(workspace) &&
        powerwatch::ha::offline_sdk_event_smoke() &&
        powerwatch::ha::offline_mqtt_client_smoke();
}
#endif
