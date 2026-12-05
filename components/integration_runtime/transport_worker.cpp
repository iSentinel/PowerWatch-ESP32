#include "worker_stack_diagnostics.hpp"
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
std::atomic<HttpsLiveGate> qualified{nullptr};
bool live_gate() {
    const auto gate=qualified.load();
    return gate && gate() && station_ready() && clock_plausible();
}

TransportReport dispatch_once(const Dispatch& request) {
    OutboundArbiter::Lease lease(outbound_https);
    if (!lease) return {false,!outbound_https.locked()};
    if (!live_gate()) return {false,true};
    const auto result=execute_dispatch(request,true,true,mailbox.cancellation(),live_gate);
    if (!result.cleanup_ok) lease.cleanup_failed();
    return result;
}

void worker(void*) {
    WorkerStackDiagnostics stack{"https",8192};
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        Dispatch request{};
        if (!mailbox.take(request)) continue;
        // Recheck independent qualification and local readiness after acquiring
        // the outbound lease; the SDK adapter rechecks during async steps.
        const auto token = request.request.token;
        const auto result = dispatch_once(request);
        request = {};
        mailbox.complete(token, result);
        stack.report();
    }
}
}

esp_err_t start_transport_worker(bool admitted,HttpsLiveGate gate) {
    if (!admitted || !gate || !gate()) return ESP_ERR_INVALID_STATE;
    bool expected=false;
    if (!reserved.compare_exchange_strong(expected,true)) return ESP_ERR_INVALID_STATE;
    qualified.store(gate);
    TaskHandle_t task=nullptr;
    if (xTaskCreate(worker, "pw_https", 8192, nullptr, 3, &task) != pdPASS)
        return ESP_ERR_NO_MEM;
    handle.store(task);
    return ESP_OK;
}

bool submit_transport(const Dispatch& request, bool network, bool time_valid,
                      HttpsLiveGate gate) {
    const auto task=handle.load();
    if (!task || !network || !time_valid || !gate || gate!=qualified.load() ||
        !live_gate() || !mailbox.submit(request))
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
