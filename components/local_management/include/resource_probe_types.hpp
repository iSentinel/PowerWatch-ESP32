#pragma once
#include <cstdint>

namespace powerwatch {
struct ResourceProbe {
    bool available=false;
    std::uint32_t internal_free=0,internal_min=0,internal_largest=0;
    std::uint32_t psram_free=0,psram_largest=0,main_stack_min=0;
    std::uint32_t capture_us=0;
};
// main_stack_min is the legacy field name; the SDK reports the calling task.
inline bool valid_resource_probe(const ResourceProbe& r) {
    return r.available && r.internal_min<=r.internal_free &&
        r.internal_largest<=r.internal_free && r.psram_largest<=r.psram_free &&
        r.capture_us<=10000;
}
}
