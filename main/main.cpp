#include "board.hpp"
#include "monitor_controls.hpp"
#include "delivery_nvs.hpp"
#include "bot_reply.hpp"
#include "bot_post.hpp"
#include "telegram_runtime.hpp"
#include "telegram_worker.hpp"
#include "voltage_report.hpp"
#include "diagnostic_cadence.hpp"
#include "geek_display.hpp"
#include "monitor_model.hpp"
#include "geek_storage.hpp"
#include "settings_probe.hpp"
#include "wifi_station.hpp"
#include "integration_runtime.hpp"
#include "hybrid_display.hpp"
#include "local_hybrid.hpp"
#include "hybrid_nvs.hpp"
#include "ping_worker.hpp"
#include "sdkconfig.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "power_state.hpp"
#include "shelly_decode.hpp"
#include "shelly_transport.hpp"
#include "shelly_worker.hpp"
#include "shelly_profile.hpp"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"

#if defined(CONFIG_POWERWATCH_HISTORY_LIVE) && CONFIG_POWERWATCH_HISTORY_LIVE
extern "C" void pw_history_live_step(const powerwatch::LocalHybrid& local);
#endif

namespace {
void log_resources() {
    constexpr auto internal = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    constexpr auto external = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
    ESP_LOGI("pw_resources",
        "internal_free=%u internal_min=%u internal_largest=%u psram_free=%u psram_largest=%u main_stack_min=%u",
        static_cast<unsigned>(heap_caps_get_free_size(internal)),
        static_cast<unsigned>(heap_caps_get_minimum_free_size(internal)),
        static_cast<unsigned>(heap_caps_get_largest_free_block(internal)),
        static_cast<unsigned>(heap_caps_get_free_size(external)),
        static_cast<unsigned>(heap_caps_get_largest_free_block(external)),
        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
}

void monitor_loop(powerwatch::LocalHybrid& local) {
    using namespace powerwatch;
    using namespace powerwatch::geek;
    MonitorControls controls;
    MonitorRefresh refresh;
    DiagnosticCadence diagnostics(60000);
    bool lit = true;
    auto page=MonitorPage::pattern;
#if defined(CONFIG_POWERWATCH_SCHEDULE_PREVIEW) && CONFIG_POWERWATCH_SCHEDULE_PREVIEW
    constexpr bool schedule_preview=true;
#else
    constexpr bool schedule_preview=false;
#endif
    for (;;) {
        const auto now = static_cast<std::uint64_t>(esp_timer_get_time()/1000);
        if (diagnostics.due(now)) log_resources();
        const auto before=local.state();
        const auto after=step_local_hybrid(local);
        if (before!=after) ESP_LOGI("powerwatch","local_hybrid_state=%d",
                                   static_cast<int>(after));
#if defined(CONFIG_POWERWATCH_HISTORY_LIVE) && CONFIG_POWERWATCH_HISTORY_LIVE
        pw_history_live_step(local);
#endif
        const auto action = controls.update(button_pressed(),now);
        esp_err_t rc = ESP_OK;
        if (action == MonitorAction::backlight) {
            lit = !lit;
            if (!lit) rc = backlight_set(false);
            refresh.invalidate();
        } else if (action == MonitorAction::screen) {
            page=next_monitor_page(page,schedule_preview);
            refresh.invalidate();
        }
        if (rc==ESP_OK && lit && action!=MonitorAction::none) {
            if (page==MonitorPage::pattern) rc=display_pattern();
            if (page==MonitorPage::schedule) rc=display_schedule({});
        }
        if (rc == ESP_OK && lit && page==MonitorPage::voltage) {
            const auto bound = bound_shelly_snapshot();
            const auto pair = paired_ping_snapshot();
            const auto sample = bound.snapshot;
            const auto time = static_cast<std::uint64_t>(esp_timer_get_time()/1000);
            const auto config=local.config();
            const auto model = config.enabled ?
                hybrid_display_model(config,bound,pair,time,station_ready()) :
                monitor_model(sample.observation,sample.state,time,
                              local.state()!=LocalHybridState::locked &&
                              !sample.locked,station_ready());
            if (refresh.due(model,time)) {
                const auto started = esp_timer_get_time();
                rc = display_monitor(model);
                if (rc == ESP_OK) {
                    refresh.displayed(model,time);
                    ESP_LOGD("pw_resources", "monitor_render_us=%lld",
                        static_cast<long long>(esp_timer_get_time()-started));
                }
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

#if defined(CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA) && CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA
extern "C" bool pw_management_qa();
#endif

#if defined(CONFIG_POWERWATCH_HA_QA) && CONFIG_POWERWATCH_HA_QA
extern "C" bool pw_ha_qa();
#endif

#if defined(CONFIG_POWERWATCH_ESPNOW_QA) && CONFIG_POWERWATCH_ESPNOW_QA
extern "C" bool pw_espnow_qa();
#endif

#if defined(CONFIG_POWERWATCH_HISTORY_QA) && CONFIG_POWERWATCH_HISTORY_QA
extern "C" bool pw_history_qa();
#endif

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
#if defined(CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA) && CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA
    if (!pw_management_qa()) {
        ESP_LOGE(tag, "Offline local management QA FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline local management QA PASS");
#endif
#if defined(CONFIG_POWERWATCH_HA_QA) && CONFIG_POWERWATCH_HA_QA
    if (!pw_ha_qa()) {
        ESP_LOGE(tag, "Offline Home Assistant QA FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline Home Assistant QA PASS");
#endif
#if defined(CONFIG_POWERWATCH_ESPNOW_QA) && CONFIG_POWERWATCH_ESPNOW_QA
    if (!pw_espnow_qa()) {
        ESP_LOGE(tag, "Offline ESP-NOW QA FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline ESP-NOW QA PASS");
#endif
#if defined(CONFIG_POWERWATCH_HISTORY_QA) && CONFIG_POWERWATCH_HISTORY_QA
    if (!pw_history_qa()) {
        ESP_LOGE(tag, "Offline voltage history QA FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline voltage history QA PASS");
#endif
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
    powerwatch::ShellyProfile credentials;
    if (powerwatch::load_shelly_profile(false,{192,168,1,1},credentials) ||
        meter_worker != ESP_ERR_INVALID_STATE ||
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
    const auto hybrid = powerwatch::hybrid_display_model({}, {}, {}, 0, false);
    if (hybrid.status != powerwatch::MonitorStatus::unknown ||
        monitor.status != powerwatch::MonitorStatus::unknown ||
        monitor.voltage[0][0] != '-') {
        ESP_LOGE(tag, "Offline monitor model smoke FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline monitor model smoke PASS");
    powerwatch::DeliveryNvs delivery_store(false);
    powerwatch::DeliveryRecord delivery_bytes{};
    const auto reply = powerwatch::decode_bot_reply("{}", 200, false, {});
    const std::atomic_bool cancel_post{false};
    powerwatch::TelegramProfile telegram_profile;
    const bool profile_loaded=powerwatch::load_telegram_profile(false,{},telegram_profile);
    powerwatch::TelegramRuntime telegram(false);
    const bool configured=telegram.prepare_profile(telegram_profile,1,false,0);
    const auto idle=telegram.step({}, nullptr,nullptr,cancel_post);
    const auto denied_post=powerwatch::bot_post({}, {}, nullptr,0,false,false,cancel_post);
    const auto denied_worker=powerwatch::start_telegram_worker({},0,false,nullptr);
    if (denied_worker!=ESP_ERR_INVALID_STATE ||
        powerwatch::telegram_worker_phase()!=powerwatch::TelegramPhase::disabled ||
        configured || profile_loaded || idle!=powerwatch::ChainResult::idle || denied_post.error!=ESP_ERR_INVALID_STATE || denied_post.authenticated_complete ||
        delivery_store.read(delivery_bytes) ||
        reply.outcome != powerwatch::RetryResult::uncertain) {
        ESP_LOGE(tag, "Offline Telegram admission smoke FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline Telegram admission smoke PASS");
    // Link the graphics path without generating a report or opening a sink.
    if (powerwatch::graphics::voltage_report_png({},nullptr,nullptr) ||
        powerwatch::graphics::report_png_size!=181551) {
        ESP_LOGE(tag, "Offline graphics admission smoke FAIL");
        return;
    }
    ESP_LOGI(tag, "Offline graphics admission smoke PASS");
    using namespace powerwatch::geek;
    const auto settings = powerwatch::probe_settings();
    ESP_LOGI(tag, "NVS state=%d result=%s (no automatic erase)",
             static_cast<int>(settings.state), esp_err_to_name(settings.result));
#if defined(CONFIG_POWERWATCH_SD_PROBE) && CONFIG_POWERWATCH_SD_PROBE
    const auto sd = probe_sd();
    ESP_LOGI(tag, "SD metadata: %s, capacity=%llu, deinit=%s",
             esp_err_to_name(sd.result),
             static_cast<unsigned long long>(sd.capacity_bytes),
             esp_err_to_name(sd.deinit_result));
#else
    ESP_LOGI(tag, "Optional SD diagnostics disabled");
#endif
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
    powerwatch::LocalHybrid local;
#if defined(CONFIG_POWERWATCH_LOCAL_HYBRID) && CONFIG_POWERWATCH_LOCAL_HYBRID
    powerwatch::HybridProfile profile{};
    if (settings.state==powerwatch::SettingsState::supported &&
        wifi==ESP_OK && powerwatch::load_hybrid_profile(true,profile))
        local.configure(profile,true);
#endif
    monitor_loop(local);
}
