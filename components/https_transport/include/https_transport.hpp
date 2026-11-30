#pragma once
#include "esp_err.h"
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace powerwatch {
struct HttpsResult {
    esp_err_t error = ESP_FAIL;
    int status = 0;
    std::size_t body_bytes = 0;
    std::uint64_t retry_after_ms = 0;
    bool rejected = false;
    bool body_exact_ok = false;
    bool cleanup_ok = false;
};

// Single-owner, GET-only, no body retention. Do not enable live adapters yet.
// Cancellation is cooperative; caller must keep the request owned until return.
HttpsResult https_get(const char* url, bool network_ready, bool trusted_time,
                      const std::atomic_bool& cancel);
}
