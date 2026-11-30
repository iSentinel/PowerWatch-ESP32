#include "ping_worker.hpp"
#include "icmp_probe.hpp"
#include "ping_runtime.hpp"
#include "wifi_station.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
IPv4 target{};
TaskHandle_t handle = nullptr;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
PingSnapshot snapshot{};

std::uint64_t now_ms() {
    return static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
}

void publish(const PingRuntime& runtime) {
    const auto now = now_ms();
    portENTER_CRITICAL(&lock);
    snapshot = {runtime.state(), now, runtime.locked()};
    portEXIT_CRITICAL(&lock);
}

void run(void*) {
    PingRuntime runtime;
    const std::atomic_bool cancelled{false};
    for (;;) {
        const auto command = runtime.tick(now_ms(), station_local_target(target));
        if (command.action == PingCommand::Action::start) {
            // Synchronous probe owns exactly one socket; it independently
            // checks live subnet admission while waiting for an echo.
            const auto result = probe_icmp(target, true, cancelled);
            runtime.finish(command.token, result.sample, result.cleanup_ok,
                           now_ms(), station_local_target(target));
        }
        publish(runtime);
        if (runtime.locked()) break;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    // Keep ownership latched; never create a replacement after cleanup failure.
    vTaskDelete(nullptr);
}
}

esp_err_t start_ping_worker(const IPv4& address, bool opt_in) {
    if (!opt_in || handle) return ESP_ERR_INVALID_STATE;
    if (!private_target(address)) return ESP_ERR_INVALID_ARG;
    portENTER_CRITICAL(&lock);
    target = address;
    portEXIT_CRITICAL(&lock);
    if (xTaskCreate(run, "pw_ping", 4096, nullptr, 3, &handle) != pdPASS)
        return ESP_ERR_NO_MEM;
    return ESP_OK;
}

PingSnapshot ping_worker_snapshot() {
    portENTER_CRITICAL(&lock);
    auto result = snapshot;
    const auto address = target;
    portEXIT_CRITICAL(&lock);
    result.state = current_ping(result, now_ms(), station_local_target(address));
    return result;
}
}
