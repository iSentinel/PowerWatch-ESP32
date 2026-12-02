#include "clock_service.hpp"
#include "clock_policy.hpp"
#include "time_capture.hpp"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include <ctime>

namespace powerwatch {
namespace {
ClockPolicy policy;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
bool initialized = false; // start/stop only by single owner
bool accepting = false; // guarded with policy

std::uint64_t now_ms() {
    return static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
}

void synced(struct timeval* value) {
    if (!value) return;
    const auto now = now_ms();
    portENTER_CRITICAL(&lock);
    if (accepting) policy.observe(value->tv_sec, now);
    portEXIT_CRITICAL(&lock);
}

void set_accepting(bool enabled) {
    portENTER_CRITICAL(&lock);
    accepting = enabled;
    policy.invalidate();
    portEXIT_CRITICAL(&lock);
}
}

esp_err_t start_clock(bool opt_in, bool network_ready) {
    if (!opt_in || !network_ready || initialized) return ESP_ERR_INVALID_STATE;
    esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    cfg.start = false;
    cfg.sync_cb = synced;
    cfg.server_from_dhcp = false;
    auto rc = esp_netif_sntp_init(&cfg);
    if (rc != ESP_OK) return rc;
    initialized = true;
    set_accepting(true);
    rc = esp_netif_sntp_start();
    if (rc != ESP_OK) stop_clock();
    return rc;
}

void stop_clock() {
    set_accepting(false);
    if (initialized) {
        esp_netif_sntp_deinit();
        initialized = false;
    }
}

bool read_local_time(TimeReading& out) {
    return capture_time_reading(esp_timer_get_time,
        [] { return static_cast<std::int64_t>(std::time(nullptr)); },out);
}

bool clock_plausible() {
    TimeReading now{};
    if (!read_local_time(now)) return false;
    portENTER_CRITICAL(&lock);
    const bool result = accepting && policy.plausible(now.epoch, now.monotonic_ms);
    portEXIT_CRITICAL(&lock);
    return result;
}
}
