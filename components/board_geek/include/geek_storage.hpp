#pragma once

#include <cstdint>
#include "esp_err.h"

namespace powerwatch::geek {
struct SdProbe {
    esp_err_t result = ESP_FAIL;
    std::uint64_t capacity_bytes = 0;
    esp_err_t deinit_result = ESP_OK;
};

// Probe SD metadata once; no filesystem mount, format, or sector writes.
SdProbe probe_sd();
}
