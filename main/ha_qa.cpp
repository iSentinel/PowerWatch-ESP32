#include "sdkconfig.h"

#if defined(CONFIG_POWERWATCH_HA_QA) && CONFIG_POWERWATCH_HA_QA
#include "ha_qa_smoke.hpp"
#include "mqtt_sdk_events.hpp"
#include "mqtt_sdk_qa.hpp"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
static powerwatch::ha::HaQaWorkspace workspace;
static powerwatch::ha::MqttQaWorkspace client_workspace;
bool repeated_client_qa() {
    using namespace powerwatch::ha;
    for(unsigned i=0;i<MqttQaWorkspace::cycles;++i) {
        const auto result=offline_mqtt_client_smoke(client_workspace);
        const auto completed=client_workspace.completed();
        if(result!=MqttQaResult::ready && result!=MqttQaResult::complete) {
            ESP_LOGE("pw_ha_qa","unstarted MQTT FAIL completed=%u result=%u",
                     completed,static_cast<unsigned>(result));
            return false;
        }
        if(completed%10==0)
            ESP_LOGI("pw_ha_qa","unstarted MQTT cycles=%u/%u",
                     completed,MqttQaWorkspace::cycles);
        if(result==MqttQaResult::complete) return true;
        vTaskDelay(1);
    }
    return false;
}
}
extern "C" bool pw_ha_qa() {
    ESP_LOGI("pw_ha_qa","offline synthetic workspace=%u",
             static_cast<unsigned>(sizeof(workspace)));
    return powerwatch::ha::offline_ha_smoke(workspace) &&
        powerwatch::ha::offline_sdk_event_smoke() &&
        repeated_client_qa();
}
#endif
