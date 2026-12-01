#include "transport_worker.hpp"
#include "dispatch_transport.hpp"
#include "outbound_lease.hpp"
#include "wifi_station.hpp"
#include "clock_service.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
TransportMailbox mailbox;
std::atomic<TaskHandle_t> handle{nullptr};
std::atomic_bool reserved{false};

TransportReport dispatch_once(const Dispatch& request) {
    OutboundArbiter::Lease lease(outbound_https);
    if (!lease) return {false,!outbound_https.locked()};
    const auto result=execute_dispatch(request,station_ready(),clock_plausible(),
                                       mailbox.cancellation());
    if (!result.cleanup_ok) lease.cleanup_failed();
    return result;
}

void worker(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        Dispatch request{};
        if (!mailbox.take(request)) continue;
        // Recheck local readiness just before the SDK call. External trust
        // is still the supervisor's obligation; cancellation is cooperative.
        const auto token = request.request.token;
        const auto result = dispatch_once(request);
        request = {};
        mailbox.complete(token, result);
    }
}
}

esp_err_t start_transport_worker(bool admitted) {
    if (!admitted) return ESP_ERR_INVALID_STATE;
    bool expected=false;
    if (!reserved.compare_exchange_strong(expected,true)) return ESP_ERR_INVALID_STATE;
    TaskHandle_t task=nullptr;
    if (xTaskCreate(worker, "pw_https", 8192, nullptr, 3, &task) != pdPASS)
        return ESP_ERR_NO_MEM;
    handle.store(task);
    return ESP_OK;
}

bool submit_transport(const Dispatch& request, bool network, bool time_valid) {
    const auto task=handle.load();
    if (!task || !network || !time_valid || !mailbox.submit(request))
        return false;
    xTaskNotifyGive(task);
    return true;
}

bool cancel_transport(std::uint64_t token) {
    return handle && mailbox.cancel(token);
}

bool poll_transport(Completion& result) {
    return handle && mailbox.poll(result);
}
}
