#pragma once
#include <cstdint>

namespace powerwatch {
// Plausibility bounds, not authenticated time. Revalidate after sync expiry.
class ClockPolicy {
public:
    static constexpr std::int64_t earliest = 1767225600; // 2026-01-01 UTC
    static constexpr std::int64_t latest = 2145916800;   // 2038-01-01 UTC
    static constexpr std::uint64_t max_age_ms = 24ULL * 60 * 60 * 1000;
    bool observe(std::int64_t epoch, std::uint64_t monotonic_ms) {
        valid_ = epoch >= earliest && epoch < latest;
        epoch_ = epoch;
        monotonic_ = monotonic_ms;
        return valid_;
    }
    bool plausible(std::int64_t epoch, std::uint64_t monotonic_ms) const {
        if (!valid_ || monotonic_ms < monotonic_ || epoch < earliest ||
            epoch >= latest || monotonic_ms - monotonic_ > max_age_ms)
            return false;
        const auto expected = epoch_ +
            static_cast<std::int64_t>((monotonic_ms - monotonic_) / 1000);
        const auto delta = epoch - expected;
        return delta >= -5 && delta <= 5;
    }
    void invalidate() { valid_ = false; }
private:
    bool valid_ = false;
    std::int64_t epoch_ = 0;
    std::uint64_t monotonic_ = 0;
};
}
