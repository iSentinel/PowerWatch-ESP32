#include "supervisor.hpp"
#include "reliability.hpp"
#include "shelly_worker.hpp"
#include "task_watchdog.hpp"
#include "telegram_worker.hpp"
#include "wifi_station.hpp"
#include "uptime.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
constexpr TickType_t check_period = pdMS_TO_TICKS(5000);
bool shelly_expected = false;
bool shelly_seen = false;  // latched: one good reading is enough

ModuleHealth read_health() {
    ModuleHealth health;
    health.wifi_stopped = station_stopped();
    const auto shelly = shelly_worker_snapshot();
    health.shelly_latched = shelly.locked;
    shelly_seen = shelly_seen || shelly.observation.received;
    health.shelly_seen = !shelly_expected || shelly_seen;
    health.telegram_stuck = telegram_worker_stuck(uptime_ms());
    return health;
}

void run(void*) {
    SupervisorPolicy policy;
    TaskWatchdog watchdog;
    for (;;) {
        watchdog.feed();
        const auto now = uptime_ms();
        RestartReason reason = RestartReason::none;
        const auto verdict = policy.step(read_health(), now, reason);
        if (verdict == SupervisorVerdict::healthy) mark_boot_healthy();
        if (verdict == SupervisorVerdict::restart) restart_for(reason);
        vTaskDelay(check_period);
    }
}
}  // namespace

esp_err_t start_supervisor(bool expect_shelly) {
    shelly_expected = expect_shelly;
    const auto created = xTaskCreate(run, "pw_supervisor", 3072, nullptr, 2, nullptr);
    return created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
}  // namespace powerwatch
