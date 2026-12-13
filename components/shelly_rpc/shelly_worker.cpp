#include "shelly_worker.hpp"
#include "shelly_digest.hpp"
#include "wifi_station.hpp"
#include "task_watchdog.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstring>

namespace powerwatch {
namespace {
IPv4 target{};
std::array<char, 97> realm{};
std::array<char, 129> password{};
TaskHandle_t handle = nullptr;
bool reserved = false;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
MeasurementSnapshot published{};

std::uint64_t now_ms() {
    return static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
}

void publish(const MeasurementRuntime& runtime) {
    const auto value = runtime.snapshot(now_ms());
    portENTER_CRITICAL(&lock);
    published = value;
    portEXIT_CRITICAL(&lock);
}

void poll_until_locked() {
    MeasurementRuntime runtime;
    const std::atomic_bool cancel{false};
    const ShellyAuth auth{realm.data(), password.data(), true};
    TaskWatchdog watchdog;
    for (;;) {
        watchdog.feed();
        if (runtime.begin(now_ms(), station_local_target(target))) {
            const auto result = read_shelly(target, true, cancel, auth);
            runtime.finish(result.reading.observation, result.error == ESP_OK,
                           result.cleanup_ok, now_ms(), station_local_target(target));
        }
        publish(runtime);
        if (runtime.locked()) return;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void run(void*) {
    poll_until_locked();
    wipe_digest(password.data(), password.size());
    vTaskDelete(nullptr);
}
}

esp_err_t start_shelly_worker(const IPv4& address, bool opt_in, ShellyAuth auth) {
    if (!opt_in) return ESP_ERR_INVALID_STATE;
    if (!private_target(address) || !auth.required || auth.realm.empty() ||
        auth.realm.size() >= realm.size() || auth.password.empty() ||
        auth.password.size() >= password.size() ||
        auth.realm.find('\0') != auth.realm.npos ||
        auth.password.find('\0') != auth.password.npos) return ESP_ERR_INVALID_ARG;
    portENTER_CRITICAL(&lock);
    if (reserved) {
        portEXIT_CRITICAL(&lock);
        return ESP_ERR_INVALID_STATE;
    }
    reserved = true;
    target = address;
    portEXIT_CRITICAL(&lock);
    std::memcpy(realm.data(), auth.realm.data(), auth.realm.size());
    std::memcpy(password.data(), auth.password.data(), auth.password.size());
    if (xTaskCreate(run, "pw_shelly", 8192, nullptr, 3, &handle) != pdPASS) {
        wipe_digest(password.data(), password.size());
        realm.fill(0);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

BoundMeasurement bound_shelly_snapshot() {
    portENTER_CRITICAL(&lock);
    const auto value = published;
    const auto address = target;
    portEXIT_CRITICAL(&lock);
    return {address,fresh_measurement(value, now_ms(), station_local_target(address))};
}

MeasurementSnapshot shelly_worker_snapshot() {
    return bound_shelly_snapshot().snapshot;
}
}
