#include "ping_worker.hpp"
#include "icmp_probe.hpp"
#include "ping_runtime.hpp"
#include "wifi_station.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
IPv4 target{}, reference{};
TaskHandle_t handle = nullptr;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
PingSnapshot snapshot{};
PairedPingSnapshot pair_snapshot{};
bool reserved=false;

std::uint64_t now_ms() {
    return static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
}

void publish(const PingRuntime& runtime) {
    const auto now = now_ms();
    portENTER_CRITICAL(&lock);
    snapshot = {runtime.state(), now, runtime.locked()};
    portEXIT_CRITICAL(&lock);
}

bool pair_admitted() {
    return station_local_target(target) && station_local_target(reference);
}

void run_pair(void*) {
    PairedPing runtime(target,reference);
    const std::atomic_bool cancelled{false};
    for (;;) {
        if (runtime.begin(now_ms(),pair_admitted())) {
            const auto first=probe_icmp(target,true,cancelled);
            ProbeResult second{};
            if (first.cleanup_ok && pair_admitted())
                second=probe_icmp(reference,true,cancelled);
            runtime.finish(first.sample,second.sample,
                first.cleanup_ok && second.cleanup_ok,now_ms(),pair_admitted());
        }
        const auto value=runtime.snapshot(now_ms());
        portENTER_CRITICAL(&lock);
        pair_snapshot=value;
        portEXIT_CRITICAL(&lock);
        if (runtime.locked()) break;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    vTaskDelete(nullptr);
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

namespace {
esp_err_t launch(const IPv4& address,const IPv4& other,bool paired) {
    portENTER_CRITICAL(&lock);
    if (reserved) {
        portEXIT_CRITICAL(&lock);
        return ESP_ERR_INVALID_STATE;
    }
    reserved=true;
    target=address;
    reference=other;
    portEXIT_CRITICAL(&lock);
    if (xTaskCreate(paired?run_pair:run,"pw_ping",4096,nullptr,3,&handle)!=pdPASS)
        return ESP_ERR_NO_MEM;
    return ESP_OK;
}
}

esp_err_t start_ping_worker(const IPv4& address,bool opt_in) {
    if (!opt_in) return ESP_ERR_INVALID_STATE;
    if (!private_target(address)) return ESP_ERR_INVALID_ARG;
    return launch(address,{},false);
}

esp_err_t start_paired_ping_worker(const IPv4& meter,const IPv4& other,bool opt_in) {
    if (!opt_in) return ESP_ERR_INVALID_STATE;
    if (!pair_valid(meter,other)) return ESP_ERR_INVALID_ARG;
    return launch(meter,other,true);
}

PairedPingSnapshot paired_ping_snapshot() {
    portENTER_CRITICAL(&lock);
    const auto value=pair_snapshot;
    portEXIT_CRITICAL(&lock);
    return fresh_pair(value,now_ms(),station_local_target(value.meter) &&
                      station_local_target(value.reference));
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
