#pragma once
#include "esp_timer.h"
#include <cstdint>

namespace powerwatch {
// Milliseconds since boot. Never goes back and is not affected by
// network time changes, so use it for timeouts and intervals.
inline std::uint64_t uptime_ms() {
    return static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
}
}  // namespace powerwatch
