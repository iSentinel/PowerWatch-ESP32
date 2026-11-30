#include "transport_worker.hpp"
#include "dispatch_transport.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
TransportMailbox mailbox;
TaskHandle_t handle = nullptr;

void worker(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        Dispatch request{};
        if (!mailbox.take(request)) continue;
        // Readiness was checked on admission. Supervisor cancels if it changes.
        const auto token = request.request.token;
        const auto result = execute_dispatch(request, true, true,
                                             mailbox.cancellation());
        request = {};
        mailbox.complete(token, result);
    }
}
}

esp_err_t start_transport_worker(bool admitted) {
    if (!admitted || handle) return ESP_ERR_INVALID_STATE;
    if (xTaskCreate(worker, "pw_https", 8192, nullptr, 3, &handle) != pdPASS)
        return ESP_ERR_NO_MEM;
    return ESP_OK;
}

bool submit_transport(const Dispatch& request, bool network, bool time_valid) {
    if (!handle || !network || !time_valid || !mailbox.submit(request))
        return false;
    xTaskNotifyGive(handle);
    return true;
}

bool cancel_transport(std::uint64_t token) {
    return handle && mailbox.cancel(token);
}

bool poll_transport(Completion& result) {
    return handle && mailbox.poll(result);
}
}
