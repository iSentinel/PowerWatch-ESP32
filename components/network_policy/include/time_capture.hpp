#pragma once
#include "qualified_time.hpp"

namespace powerwatch {
// Bracket a local seconds-resolution UTC read with monotonic microseconds.
// This checks sample coherence only; it does not establish clock authenticity.
constexpr std::int64_t max_clock_capture_us=10000;

template<class Monotonic,class Wall>
bool capture_time_reading(Monotonic&& monotonic,Wall&& wall,TimeReading& out) {
    out={};
    const std::int64_t before=monotonic();
    if (before<0) return false;
    const std::int64_t epoch=wall();
    const std::int64_t after=monotonic();
    if (after<before || after-before>max_clock_capture_us ||
        epoch<ClockPolicy::earliest || epoch>=ClockPolicy::latest) return false;
    const auto midpoint=before+(after-before)/2;
    out={epoch,static_cast<std::uint64_t>(midpoint/1000)};
    return true;
}
}
