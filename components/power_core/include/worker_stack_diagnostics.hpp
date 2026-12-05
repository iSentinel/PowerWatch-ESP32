#pragma once
#include <cstdint>
#include "diagnostic_cadence.hpp"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
// Task-local observation only. Never retain or inspect another task handle.
class WorkerStackDiagnostics {
public:
    WorkerStackDiagnostics(const char* name, std::uint32_t configured)
        : name_(name), configured_(configured) {}
    void report() {
        const auto now=esp_timer_get_time();
        if (now<0 || !cadence_.due(static_cast<std::uint64_t>(now/1000))) return;
        const auto value=uxTaskGetStackHighWaterMark(nullptr);
        if (static_cast<std::uint64_t>(value)>configured_) {
            ESP_LOGW("pw_stack","worker=%s sample unavailable",name_);
            return;
        }
        ESP_LOGI("pw_stack","worker=%s stack_min=%u configured=%u",name_,
                 static_cast<unsigned>(value),static_cast<unsigned>(configured_));
    }
private:
    const char* name_;
    std::uint32_t configured_;
    DiagnosticCadence cadence_{60000};
};
}
