#include "health_worker.hpp"
#include "health_ping.hpp"
#include "https_transport.hpp"
#include "https_turn.hpp"
#include "reply_token.hpp"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
constexpr char tag[] = "pw_health";
constexpr std::uint64_t busy_pause_ms = 1000;

std::string_view check_uuid;
HealthSource health_source = nullptr;
std::atomic_bool started{false};

// One signal. Returns how long to wait before the next one.
std::uint64_t send_signal() {
    Endpoint url{};
    if (!healthchecks_endpoint(url, true, check_uuid, health_source())) return health_retry_ms;
    const std::atomic_bool cancel{false};
    HttpsResult result{};
    const bool sent = take_https_turn([&] {
        result = https_get(url.data(), true, true, cancel);
        return result.cleanup_ok;
    });
    if (!sent) return busy_pause_ms;
    // An unknown check also gets status 200, but not the exact answer "OK".
    const bool accepted = healthchecks_accepted(result.error == ESP_OK, result.cleanup_ok,
                                                result.status, result.body_exact_ok);
    if (!accepted)
        ESP_LOGW(tag, "signal not accepted: %s, HTTP %d", esp_err_to_name(result.error),
                 result.status);
    return health_pause_ms(accepted, result.retry_after_ms);
}

void run(void*) {
    for (;;) vTaskDelay(pdMS_TO_TICKS(send_signal()));
}
}  // namespace

esp_err_t start_health_worker(std::string_view uuid, HealthSource source) {
    if (!uuid_valid(uuid) || !source) return ESP_ERR_INVALID_ARG;
    if (started.exchange(true)) return ESP_ERR_INVALID_STATE;
    check_uuid = uuid;
    health_source = source;
    return xTaskCreate(run, "pw_health", 8192, nullptr, 2, nullptr) == pdPASS ? ESP_OK
                                                                              : ESP_ERR_NO_MEM;
}
}  // namespace powerwatch
