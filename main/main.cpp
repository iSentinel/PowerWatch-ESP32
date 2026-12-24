#include "board.hpp"
#include "boot_smoke.hpp"
#include "monitor_controls.hpp"
#include "diagnostic_cadence.hpp"
#include "geek_display.hpp"
#include "monitor_model.hpp"
#include "monitor_since.hpp"
#include "clock_service.hpp"
#include "telegram_worker.hpp"
#include <ctime>
#include "geek_storage.hpp"
#include "settings_probe.hpp"
#include "wifi_station.hpp"
#include "hybrid_display.hpp"
#include "local_hybrid.hpp"
#include "hybrid_nvs.hpp"
#include "ping_worker.hpp"
#include "reliability.hpp"
#include "supervisor.hpp"
#include "telegram_start.hpp"
#include "task_watchdog.hpp"
#include "uptime.hpp"
#include "sdkconfig.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "power_state.hpp"
#include "shelly_worker.hpp"
#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"

namespace {
constexpr char tag[] = "powerwatch";

#if defined(CONFIG_POWERWATCH_SCHEDULE_PREVIEW) && CONFIG_POWERWATCH_SCHEDULE_PREVIEW
constexpr bool schedule_preview = true;
#else
constexpr bool schedule_preview = false;
#endif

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

// Screen state owned by the main loop.
struct MonitorScreen {
    powerwatch::MonitorRefresh refresh;
    powerwatch::StatusSince since;
    powerwatch::MonitorPage page = powerwatch::MonitorPage::pattern;
    bool lit = true;
};

// Apply a button action: toggle the backlight or switch the page.
esp_err_t apply_action(MonitorScreen& screen, powerwatch::MonitorAction action) {
    using namespace powerwatch;
    using namespace powerwatch::geek;
    esp_err_t rc = ESP_OK;
    if (action == MonitorAction::backlight) {
        screen.lit = !screen.lit;
        if (!screen.lit) rc = backlight_set(false);
        screen.refresh.invalidate();
    } else if (action == MonitorAction::screen) {
        screen.page = next_monitor_page(screen.page, schedule_preview);
        screen.refresh.invalidate();
    }
    if (rc == ESP_OK && screen.lit && action != MonitorAction::none) {
        if (screen.page == MonitorPage::pattern) rc = display_pattern();
        if (screen.page == MonitorPage::schedule) rc = display_schedule({});
    }
    return rc;
}

// Telegram bot state for the "TG" mark on the screen.
powerwatch::TelegramBadge telegram_badge() {
    using powerwatch::TelegramPhase;
    switch (powerwatch::telegram_worker_phase()) {
    case TelegramPhase::running: return powerwatch::TelegramBadge::working;
    case TelegramPhase::waiting: return powerwatch::TelegramBadge::waiting;
    case TelegramPhase::locked: return powerwatch::TelegramBadge::locked;
    default: return powerwatch::TelegramBadge::off;
    }
}

// Add "since 14:05" and the Telegram mark to the voltage page.
void add_state_details(MonitorScreen& screen, powerwatch::MonitorModel& model) {
    const std::int64_t unix_now = powerwatch::clock_plausible()
        ? static_cast<std::int64_t>(std::time(nullptr)) : 0;
    model.since = powerwatch::kyiv_clock(screen.since.update(model.status, unix_now));
    model.telegram = telegram_badge();
}

// Redraw the voltage page when the shown values changed.
esp_err_t draw_voltage(MonitorScreen& screen, powerwatch::LocalHybrid& local) {
    using namespace powerwatch;
    using namespace powerwatch::geek;
    const auto bound = bound_shelly_snapshot();
    const auto pair = paired_ping_snapshot();
    const auto sample = bound.snapshot;
    const auto time = powerwatch::uptime_ms();
    auto config = local.config();
    config.limits = powerwatch::limits_in_use(config.limits);
    auto model = config.enabled ?
        hybrid_display_model(config, bound, pair, time, station_ready()) :
        monitor_model(sample.observation, sample.state, time,
                      local.state() != LocalHybridState::locked && !sample.locked,
                      station_ready());
    add_state_details(screen, model);
    if (!screen.refresh.due(model, time)) return ESP_OK;
    const auto started = esp_timer_get_time();
    const auto rc = display_monitor(model);
    if (rc == ESP_OK) {
        screen.refresh.displayed(model, time);
        ESP_LOGD("pw_resources", "monitor_render_us=%lld",
                 static_cast<long long>(esp_timer_get_time() - started));
    }
    return rc;
}

// One pass of the main loop: hybrid step, button, screen.
esp_err_t monitor_step(MonitorScreen& screen, powerwatch::LocalHybrid& local,
                       powerwatch::MonitorControls& controls) {
    using namespace powerwatch;
    using namespace powerwatch::geek;
    const auto before = local.state();
    const auto after = powerwatch::step_local_hybrid(local);
    if (before != after)
        ESP_LOGI(tag, "local_hybrid_state=%d", static_cast<int>(after));
    const auto action = controls.update(button_pressed(), powerwatch::uptime_ms());
    auto rc = apply_action(screen, action);
    if (rc == ESP_OK && screen.lit && screen.page == MonitorPage::voltage)
        rc = draw_voltage(screen, local);
    if (rc == ESP_OK && screen.lit && action == MonitorAction::backlight)
        rc = backlight_set(true);
    return rc;
}

// monitor: the local monitor runs, so the voltage page is shown first;
// otherwise the screen test pattern is (first hardware acceptance).
[[noreturn]] void monitor_loop(powerwatch::LocalHybrid& local, bool monitor) {
    powerwatch::MonitorControls controls;
    powerwatch::DiagnosticCadence diagnostics(60000);
    powerwatch::TaskWatchdog watchdog;
    MonitorScreen screen;
    if (monitor) screen.page = powerwatch::MonitorPage::voltage;
    for (;;) {
        watchdog.feed();
        if (diagnostics.due(powerwatch::uptime_ms())) log_resources();
        const auto rc = monitor_step(screen, local, controls);
        if (rc != ESP_OK) {
            powerwatch::geek::backlight_set(false);
            ESP_LOGE(tag, "LCD control failed: %s", esp_err_to_name(rc));
            powerwatch::restart_for(powerwatch::RestartReason::lcd_failure);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
}  // namespace

#if defined(CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA) && CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA
extern "C" bool pw_management_qa();
#endif

#if defined(CONFIG_POWERWATCH_HA_QA) && CONFIG_POWERWATCH_HA_QA
extern "C" bool pw_ha_qa();
#endif

#if defined(CONFIG_POWERWATCH_ESPNOW_QA) && CONFIG_POWERWATCH_ESPNOW_QA
extern "C" bool pw_espnow_qa();
#endif

namespace {
// Stop on boards that do not match the selected board profile.
// A restart cannot fix this, so the caller just returns.
bool hardware_matches() {
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    uint32_t flash = 0;
    const auto flash_result = esp_flash_get_size(nullptr, &flash);
    const auto psram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    // The version comes from PROJECT_VER in the top-level CMakeLists.txt.
    ESP_LOGI(tag, "%s board=%s cores=%d IDF=%s",
             esp_app_get_description()->version, powerwatch::board::name,
             chip.cores, esp_get_idf_version());
    ESP_LOGI(tag, "flash=%lu psram_heap=%u internal_free=%u",
             static_cast<unsigned long>(flash), static_cast<unsigned>(psram),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
    if (flash_result == ESP_OK && flash == powerwatch::board::flash_bytes &&
        psram != 0 && psram <= powerwatch::board::psram_bytes) return true;
    ESP_LOGE(tag, "Memory profile mismatch; hardware qualification required");
    return false;
}

// Optional offline diagnostics selected in menuconfig.
bool qa_diagnostics_pass() {
#if defined(CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA) && CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA
    if (!pw_management_qa()) {
        ESP_LOGE(tag, "Offline local management QA FAIL");
        return false;
    }
    ESP_LOGI(tag, "Offline local management QA PASS");
#endif
#if defined(CONFIG_POWERWATCH_HA_QA) && CONFIG_POWERWATCH_HA_QA
    if (!pw_ha_qa()) {
        ESP_LOGE(tag, "Offline Home Assistant QA FAIL");
        return false;
    }
    ESP_LOGI(tag, "Offline Home Assistant QA PASS");
#endif
#if defined(CONFIG_POWERWATCH_ESPNOW_QA) && CONFIG_POWERWATCH_ESPNOW_QA
    if (!pw_espnow_qa()) {
        ESP_LOGE(tag, "Offline ESP-NOW QA FAIL");
        return false;
    }
    ESP_LOGI(tag, "Offline ESP-NOW QA PASS");
#endif
#if defined(CONFIG_POWERWATCH_BOOT_SMOKE) && CONFIG_POWERWATCH_BOOT_SMOKE
    if (!powerwatch::run_boot_smoke()) return false;
#endif
    return true;
}

powerwatch::SettingsProbe probe_storage() {
    const auto settings = powerwatch::probe_settings();
    ESP_LOGI(tag, "NVS state=%d result=%s (no automatic erase)",
             static_cast<int>(settings.state), esp_err_to_name(settings.result));
    const auto sd = powerwatch::geek::probe_sd();
    ESP_LOGI(tag, "SD metadata: %s, capacity=%llu, deinit=%s",
             esp_err_to_name(sd.result),
             static_cast<unsigned long long>(sd.capacity_bytes),
             esp_err_to_name(sd.deinit_result));
    return settings;
}

// LCD and button faults may be temporary, so they restart the device.
void start_display() {
    using namespace powerwatch::geek;
    auto result = display_init();
    if (result == ESP_OK) result = display_pattern();
    if (result != ESP_OK) {
        ESP_LOGE(tag, "LCD diagnostic failed: %s", esp_err_to_name(result));
        powerwatch::restart_for(powerwatch::RestartReason::lcd_failure);
    }
    ESP_LOGI(tag, "LCD diagnostic submitted; visual acceptance pending");
    if (button_init() != ESP_OK) {
        ESP_LOGE(tag, "Button init failed");
        powerwatch::restart_for(powerwatch::RestartReason::button_failure);
    }
}

// Start the optional Telegram status for the running local monitor.
[[maybe_unused]] void start_telegram(const powerwatch::HybridConfig& config) {
#if defined(CONFIG_POWERWATCH_TELEGRAM) && CONFIG_POWERWATCH_TELEGRAM
    if (powerwatch::start_telegram_when_online(config) != ESP_OK)
        ESP_LOGE(tag, "Telegram starter not created: out of memory");
#else
    (void)config;
#endif
}

// Start the local monitor when its profile is stored. True if it runs.
bool configure_hybrid(powerwatch::LocalHybrid& local,
                      const powerwatch::SettingsProbe& settings, esp_err_t wifi) {
#if defined(CONFIG_POWERWATCH_LOCAL_HYBRID) && CONFIG_POWERWATCH_LOCAL_HYBRID
    powerwatch::HybridProfile profile{};
    if (settings.state == powerwatch::SettingsState::supported &&
        wifi == ESP_OK && powerwatch::load_hybrid_profile(true, profile) &&
        local.configure(profile, true)) {
        start_telegram(local.config());
        return true;
    }
#else
    (void)local;
    (void)settings;
    (void)wifi;
#endif
    return false;
}
}  // namespace

extern "C" void app_main() {
    powerwatch::boot_report();
    if (!hardware_matches() || !qa_diagnostics_pass()) return;
    const auto settings = probe_storage();
    start_display();
    const auto wifi = powerwatch::start_station_if_configured(settings.state);
    if (wifi != ESP_OK) ESP_LOGW(tag, "STA configuration rejected: %s", esp_err_to_name(wifi));
    powerwatch::LocalHybrid local;
    const bool monitor = configure_hybrid(local, settings, wifi);
    if (powerwatch::start_supervisor(monitor) != ESP_OK)
        ESP_LOGE(tag, "Supervisor not started: out of memory");
    monitor_loop(local, monitor);
}
