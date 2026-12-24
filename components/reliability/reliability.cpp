#include "reliability.hpp"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdint>

namespace powerwatch {
namespace {
constexpr char tag[] = "pw_reliability";
constexpr std::uint32_t valid_marker = 0x50575231;  // "PWR1"

// RTC memory that keeps its value across software restarts, crashes and
// watchdog resets, but not across power loss. The marker tells real data
// apart from random bytes after power on.
struct RestartRecord {
    std::uint32_t marker;
    std::uint32_t restarts_in_a_row;
    std::uint8_t last_reason;
};
RTC_NOINIT_ATTR RestartRecord record;

void ensure_record() {
    if (record.marker == valid_marker) return;
    record.marker = valid_marker;
    record.restarts_in_a_row = 0;
    record.last_reason = static_cast<std::uint8_t>(RestartReason::none);
}

const char* reset_name(esp_reset_reason_t reason) {
    switch (reason) {
    case ESP_RST_POWERON: return "power_on";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT: return "interrupt_watchdog";
    case ESP_RST_TASK_WDT: return "task_watchdog";
    case ESP_RST_WDT: return "other_watchdog";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_DEEPSLEEP: return "deep_sleep";
    default: return "other";
    }
}
// A crash or a watchdog reset is an unplanned restart.
bool crashed(esp_reset_reason_t reset) {
    return reset == ESP_RST_PANIC || reset == ESP_RST_INT_WDT ||
           reset == ESP_RST_TASK_WDT || reset == ESP_RST_WDT;
}

// Crashes count like planned restarts, so a crash loop also slows down:
// the first few boots go on at once, later ones wait (see RestartBudget).
void slow_down_crash_loop() {
    const auto delay = RestartBudget::delay_ms(record.restarts_in_a_row);
    if (record.restarts_in_a_row < UINT32_MAX) ++record.restarts_in_a_row;
    if (delay <= RestartBudget::quick_delay_ms) return;
    ESP_LOGE(tag, "crash %lu in a row; waiting %lu ms before starting",
             static_cast<unsigned long>(record.restarts_in_a_row),
             static_cast<unsigned long>(delay));
    esp_task_wdt_delete(nullptr);
    vTaskDelay(pdMS_TO_TICKS(delay));
}
}  // namespace

void boot_report() {
    const auto reset = esp_reset_reason();
    if (reset == ESP_RST_POWERON) record.marker = 0;  // RTC memory is random.
    ensure_record();
    const auto saved = static_cast<RestartReason>(record.last_reason);
    ESP_LOGI(tag, "reset=%s saved_reason=%s restarts_in_a_row=%lu",
             reset_name(reset), restart_reason_name(saved),
             static_cast<unsigned long>(record.restarts_in_a_row));
    record.last_reason = static_cast<std::uint8_t>(RestartReason::none);
    if (crashed(reset)) slow_down_crash_loop();
}

void restart_for(RestartReason reason) {
    ensure_record();
    const auto delay = RestartBudget::delay_ms(record.restarts_in_a_row);
    if (record.restarts_in_a_row < UINT32_MAX) ++record.restarts_in_a_row;
    record.last_reason = static_cast<std::uint8_t>(reason);
    ESP_LOGE(tag, "restart in %lu ms: %s (restart %lu in a row)",
             static_cast<unsigned long>(delay), restart_reason_name(reason),
             static_cast<unsigned long>(record.restarts_in_a_row));
    // The wait can be long; this task must not trip the watchdog meanwhile.
    esp_task_wdt_delete(nullptr);
    vTaskDelay(pdMS_TO_TICKS(delay));
    esp_restart();
}

void mark_boot_healthy() {
    ensure_record();
    record.restarts_in_a_row = 0;
    const auto rc = esp_ota_mark_app_valid_cancel_rollback();
    ESP_LOGI(tag, "boot healthy; firmware confirmed: %s", esp_err_to_name(rc));
}

}  // namespace powerwatch
