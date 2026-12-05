#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
struct ResourceProbe {
    bool available=false;
    std::uint32_t internal_free=0,internal_min=0,internal_largest=0;
    std::uint32_t psram_free=0,psram_largest=0,main_stack_min=0;
    std::uint32_t capture_us=0;
};

// Independent SDK counters, not an atomic heap snapshot. Discard obviously
// inconsistent or delayed samples instead of publishing invented precision.
inline ResourceProbe read_resources() {
    constexpr auto internal=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
    constexpr auto external=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
    const auto before=esp_timer_get_time();
    if (before<0) return {};
    const std::array<std::uint64_t,6> values{
        heap_caps_get_free_size(internal),
        heap_caps_get_minimum_free_size(internal),
        heap_caps_get_largest_free_block(internal),
        heap_caps_get_free_size(external),
        heap_caps_get_largest_free_block(external),
        uxTaskGetStackHighWaterMark(nullptr)
    };
    const auto after=esp_timer_get_time();
    if (after<before || after-before>10000 ||
        values[1]>values[0] || values[2]>values[0] || values[4]>values[3])
        return {};
    for (const auto v:values)
        if (v>std::numeric_limits<std::uint32_t>::max()) return {};
    return {true,static_cast<std::uint32_t>(values[0]),
        static_cast<std::uint32_t>(values[1]),static_cast<std::uint32_t>(values[2]),
        static_cast<std::uint32_t>(values[3]),static_cast<std::uint32_t>(values[4]),
        static_cast<std::uint32_t>(values[5]),static_cast<std::uint32_t>(after-before)};
}
}
