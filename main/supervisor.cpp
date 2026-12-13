#include "supervisor.hpp"
#include "reliability.hpp"
#include "shelly_worker.hpp"
#include "task_watchdog.hpp"
#include "telegram_worker.hpp"
#include "wifi_station.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
constexpr TickType_t check_period = pdMS_TO_TICKS(5000);

ModuleHealth read_health() {
    ModuleHealth health;
    health.wifi_stopped = station_stopped();
    health.shelly_latched = shelly_worker_snapshot().locked;
    health.telegram_latched = telegram_worker_phase() == TelegramPhase::locked;
    return health;
}

void run(void*) {
    SupervisorPolicy policy;
    TaskWatchdog watchdog;
    for (;;) {
        watchdog.feed();
        const auto now = static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
        RestartReason reason = RestartReason::none;
        const auto verdict = policy.step(read_health(), now, reason);
        if (verdict == SupervisorVerdict::healthy) mark_boot_healthy();
        if (verdict == SupervisorVerdict::restart) restart_for(reason);
        vTaskDelay(check_period);
    }
}
}  // namespace

esp_err_t start_supervisor() {
    const auto created = xTaskCreate(run, "pw_supervisor", 3072, nullptr, 2, nullptr);
    return created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
}  // namespace powerwatch
