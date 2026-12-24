#include "telegram_start.hpp"
#include "clock_service.hpp"
#include "telegram_worker.hpp"
#include "wifi_station.hpp"
#include "esp_log.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
constexpr char tag[] = "pw_telegram_start";
constexpr TickType_t poll = pdMS_TO_TICKS(1000);
HybridConfig monitor{};

// The delivery record is tied to one boot. A random 64-bit number is
// enough to tell boots apart; 0 is reserved for "no boot".
std::uint64_t new_boot_id() {
    std::uint64_t id = 0;
    while (id == 0)
        id = (static_cast<std::uint64_t>(esp_random()) << 32) | esp_random();
    return id;
}

// Network time is required: TLS checks certificate dates. SNTP is not
// authenticated, but the TLS certificate chain is still verified.
bool time_gate() {
    return clock_plausible();
}

void wait_for(bool (*ready)()) {
    while (!ready()) vTaskDelay(poll);
}

void run(void*) {
    wait_for(station_ready);
    auto rc = start_clock(true, true);
    if (rc != ESP_OK) ESP_LOGE(tag, "SNTP start failed: %s", esp_err_to_name(rc));
    if (rc == ESP_OK) {
        wait_for(clock_plausible);
        rc = start_telegram_worker(monitor, new_boot_id(), true, time_gate);
        ESP_LOGI(tag, "Telegram worker start: %s", esp_err_to_name(rc));
    }
    vTaskDelete(nullptr);
}
}  // namespace

esp_err_t start_telegram_when_online(const HybridConfig& config) {
    monitor = config;
    monitor.power_check_uuid = {};  // not used by Telegram
    const auto created = xTaskCreate(run, "pw_tg_start", 3072, nullptr, 2, nullptr);
    return created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
}  // namespace powerwatch
