#pragma once
#include "device_status.hpp"

namespace powerwatch::management {
constexpr std::uint64_t resource_max_age_ms=60000;
struct ResourceDiagnostics {
    bool available=false;
    std::uint64_t age_ms=0;
    bool share_known=false;
    std::uint16_t largest_share_permille=0;
};
// Descriptive metrics only: neither an allocation guarantee nor an
// exact fragmentation measurement. Input counters come from the owner.
inline ResourceDiagnostics resource_diagnostics(const ResourceSnapshot& r,
                                                std::uint64_t now) {
    ResourceDiagnostics out{};
    if(!r.available || now<r.published_ms ||
       now-r.published_ms>resource_max_age_ms ||
       r.internal_min>r.internal_free || r.internal_largest>r.internal_free)
        return out;
    out.available=true;
    out.age_ms=now-r.published_ms;
    if(r.internal_free) {
        out.share_known=true;
        out.largest_share_permille=static_cast<std::uint16_t>(
            1000ULL*r.internal_largest/r.internal_free);
    }
    return out;
}
}
