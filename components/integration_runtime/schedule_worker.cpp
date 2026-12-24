#include "schedule_worker.hpp"
#include "outage_fetch.hpp"
#include "https_turn.hpp"
#include "uptime.hpp"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <ctime>

namespace powerwatch {
namespace {
constexpr char tag[] = "pw_schedule";
constexpr TickType_t refresh_pause = pdMS_TO_TICKS(10 * 60 * 1000);
constexpr TickType_t retry_pause = pdMS_TO_TICKS(60 * 1000);
constexpr TickType_t busy_pause = pdMS_TO_TICKS(1000);
constexpr std::uint64_t fresh_ms = 60 * 60 * 1000;  // an older schedule gives no warning

std::string_view group_name;
std::atomic_bool started{false};
std::atomic<std::uint64_t> checked_ms{0};  // last successful check, 0: none yet
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
schedule::OutagePlan published;

// One download. Returns how long to wait before the next one.
TickType_t refresh(schedule::OutagePlan& plan, schedule::FileVersion& version) {
    const std::atomic_bool cancel{false};
    schedule::FetchResult result{};
    const bool asked = take_https_turn([&] {
        result = schedule::fetch_outage_plan(group_name, version, plan, cancel);
        return result.cleanup_ok;
    });
    if (!asked) return busy_pause;
    if (result.error != ESP_OK) {
        ESP_LOGW(tag, "schedule not updated: %s, HTTP %d", esp_err_to_name(result.error),
                 result.status);
        return retry_pause;
    }
    portENTER_CRITICAL(&lock);
    published = plan;
    portEXIT_CRITICAL(&lock);
    checked_ms.store(uptime_ms());
    return refresh_pause;
}

void run(void*) {
    schedule::OutagePlan plan;
    schedule::FileVersion version{};
    for (;;) vTaskDelay(refresh(plan, version));
}
}  // namespace

esp_err_t start_schedule_worker(std::string_view group) {
    if (group.empty()) return ESP_ERR_INVALID_ARG;
    if (started.exchange(true)) return ESP_ERR_INVALID_STATE;
    group_name = group;
    return xTaskCreate(run, "pw_schedule", 8192, nullptr, 2, nullptr) == pdPASS ? ESP_OK
                                                                               : ESP_ERR_NO_MEM;
}

schedule::OutagePlan schedule_snapshot() {
    portENTER_CRITICAL(&lock);
    const auto plan = published;
    portEXIT_CRITICAL(&lock);
    return plan;
}

std::string_view schedule_message() {
    static schedule::PlanText text;
    if (!clock_plausible()) return {};
    return schedule::plan_text(schedule_snapshot(), std::time(nullptr), text);
}

schedule::OutageNotice schedule_notice() {
    static schedule::NoticeText text;
    const auto checked = checked_ms.load();
    if (!clock_plausible() || !checked || uptime_ms() - checked > fresh_ms) return {};
    return schedule::outage_notice(schedule_snapshot(), std::time(nullptr), text);
}
}  // namespace powerwatch
