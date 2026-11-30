#include "board.hpp"
#include "monitor_controls.hpp"
#include "geek_display.hpp"
#include "monitor_model.hpp"
#include "geek_storage.hpp"
#include "settings_probe.hpp"
#include "wifi_station.hpp"
#include "integration_runtime.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "power_state.hpp"
#include "shelly_decode.hpp"
#include "shelly_transport.hpp"
#include "shelly_worker.hpp"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"

namespace {
void monitor_loop() {
    using namespace powerwatch;
    using namespace powerwatch::geek;
    MonitorControls controls;
    MonitorRefresh refresh;
    bool lit = true, monitoring = false;
    for (;;) {
        const auto now = static_cast<std::uint64_t>(esp_timer_get_time()/1000);
        const auto action = controls.update(button_pressed(),now);
        esp_err_t rc = ESP_OK;
        if (action == MonitorAction::backlight) {
            lit = !lit;
            if (!lit) rc = backlight_set(false);
            refresh.invalidate();
        } else if (action == MonitorAction::screen) {
            monitoring = !monitoring;
            refresh.invalidate();
            if (lit && !monitoring) rc = display_pattern();
        }
        if (rc == ESP_OK && lit && action == MonitorAction::backlight && !monitoring)
            rc = display_pattern();
        if (rc == ESP_OK && lit && monitoring) {
            const auto sample = shelly_worker_snapshot();
            const auto time = static_cast<std::uint64_t>(esp_timer_get_time()/1000);
            const auto model = monitor_model(sample.observation,sample.state,time,
                                             !sample.locked,station_ready());
            if (refresh.due(model,time)) {
                rc = display_monitor(model);
                if (rc == ESP_OK) refresh.displayed(model,time);
            }
        }
        if (rc == ESP_OK && lit && action == MonitorAction::backlight)
            rc = backlight_set(true);
        if (rc != ESP_OK) {
            backlight_set(false);
            ESP_LOGE("powerwatch","LCD control failed: %s",esp_err_to_name(rc));
            return;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
}

extern "C" void app_main() {
    constexpr char tag[] = "powerwatch";
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    uint32_t flash = 0;
    const auto flash_result = esp_flash_get_size(nullptr, &flash);
    const auto psram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(tag, "0.1.0-dev board=%s cores=%d IDF=%s",
             powerwatch::board::name, chip.cores, esp_get_idf_version());
    ESP_LOGI(tag, "flash=%lu psram_heap=%u internal_free=%u",
             static_cast<unsigned long>(flash), static_cast<unsigned>(psram),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
    if (flash_result != ESP_OK || flash != powerwatch::board::flash_bytes ||
        psram == 0 || psram > powerwatch::board::psram_bytes) {
        ESP_LOGE(tag, "Memory profile mismatch; hardware qualification required");
        return;
    }
    const auto state = powerwatch::classify({}, 0, 15000, 30.0F);
    ESP_LOGI(tag, "Initial state=%s; integrations disabled",
             state == powerwatch::MainsState::unknown ? "unknown" : "invalid");
    if (!powerwatch::integration_offline_smoke()) {
        ESP_LOGE(tag, "Offline integration admission smoke FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline integration admission smoke PASS");
    const auto fixture = powerwatch::decode_em_status(
        R"({"id":0,"a_voltage":null,"b_voltage":0,"c_voltage":0})", 0);
    const std::atomic_bool cancelled{true};
    const auto rpc = powerwatch::read_shelly({192, 168, 1, 1}, false, cancelled);
    const auto meter_worker = powerwatch::start_shelly_worker({192,168,1,1}, false, {});
    if (meter_worker != ESP_ERR_INVALID_STATE ||
        powerwatch::shelly_worker_snapshot().state != powerwatch::MainsState::unknown ||
        rpc.error != ESP_ERR_INVALID_STATE || rpc.reading.observation.received ||
        !rpc.cleanup_ok || fixture.result != powerwatch::ShellyDecode::ok ||
        powerwatch::classify(fixture.observation, 0, 15000, 30) !=
            powerwatch::MainsState::unknown) {
        ESP_LOGE(tag, "Offline Shelly decoder smoke FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline Shelly decoder smoke PASS");
    const auto monitor = powerwatch::monitor_model({}, powerwatch::MainsState::unknown,
                                                   0, false, false);
    if (monitor.status != powerwatch::MonitorStatus::unknown ||
        monitor.voltage[0][0] != '-') {
        ESP_LOGE(tag, "Offline monitor model smoke FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline monitor model smoke PASS");
    using namespace powerwatch::geek;
    const auto settings = powerwatch::probe_settings();
    ESP_LOGI(tag, "NVS state=%d result=%s (no automatic erase)",
             static_cast<int>(settings.state), esp_err_to_name(settings.result));
    const auto sd = probe_sd();
    ESP_LOGI(tag, "SD metadata: %s, capacity=%llu, deinit=%s",
             esp_err_to_name(sd.result),
             static_cast<unsigned long long>(sd.capacity_bytes),
             esp_err_to_name(sd.deinit_result));
    auto result = display_init();
    if (result == ESP_OK) result = display_pattern();
    if (result != ESP_OK) {
        ESP_LOGE(tag, "LCD diagnostic failed: %s", esp_err_to_name(result));
        return;
    }
    ESP_LOGI(tag, "LCD diagnostic submitted; visual acceptance pending");
    if (button_init() != ESP_OK) {
        ESP_LOGE(tag, "Button init failed");
        return;
    }
    const auto wifi = powerwatch::start_station_if_configured(settings.state);
    if (wifi != ESP_OK) ESP_LOGW(tag, "STA configuration rejected: %s", esp_err_to_name(wifi));
    monitor_loop();
}
