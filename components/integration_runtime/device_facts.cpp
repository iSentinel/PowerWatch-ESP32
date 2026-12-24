#include "device_facts.hpp"
#include "uptime.hpp"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
const char* start_reason(esp_reset_reason_t reason) {
    switch (reason) {
    case ESP_RST_POWERON: return "увімкнення живлення";
    case ESP_RST_SW: return "перезапуск програмою";
    case ESP_RST_PANIC: return "збій програми";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "програма зависла";
    case ESP_RST_BROWNOUT: return "просідання живлення плати";
    default: return "інша";
    }
}
}  // namespace

DeviceFacts device_facts() {
    DeviceFacts facts;
    facts.uptime_s = uptime_ms() / 1000;
    facts.start_reason = start_reason(esp_reset_reason());
    wifi_ap_record_t network{};
    if (esp_wifi_sta_get_ap_info(&network) == ESP_OK) facts.wifi_dbm = network.rssi;
    facts.memory_free = esp_get_free_heap_size();
    facts.memory_lowest = esp_get_minimum_free_heap_size();
    facts.stack_lowest = uxTaskGetStackHighWaterMark(nullptr);
    return facts;
}
}  // namespace powerwatch
