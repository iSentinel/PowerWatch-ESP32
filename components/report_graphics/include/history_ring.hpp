#pragma once
#include "history_projection.hpp"

namespace powerwatch::graphics {
// Single synchronous owner; no concurrency, clock or persistent I/O.
// A new object is required for a different meter/boot scope.
struct HistoryWindow {
    std::array<HistoryPoint,report_max_samples> points{};
    std::size_t count=0;
};
class HistoryRing {
public:
    HistoryRing(const IPv4& meter,std::uint64_t boot) : meter_(meter),boot_(boot) {}
    HistoryRing(const HistoryRing&)=delete;
    HistoryRing& operator=(const HistoryRing&)=delete;
    bool append(const HistoryPoint& point,std::uint64_t now_ms);
    bool snapshot(std::uint64_t now_ms,HistoryWindow& out) const;
    bool project(std::uint64_t now_ms,std::uint64_t max_age_ms,
                 std::uint32_t gap_s,HistoryProjection& out) const;
    std::size_t size() const { return count_; }
private:
    bool point_at(std::size_t index,HistoryPoint& out) const;
    // Scope is immutable at the ring level; store only per-point data.
    struct StoredPoint {
        std::uint64_t at_ms=0;
        std::array<float,3> volts{};
        std::uint8_t valid_mask=0;
        bool received=false;
    };
    std::array<StoredPoint,report_max_samples> points_{};
    IPv4 meter_{};
    std::uint64_t boot_=0,last_now_=0;
    std::size_t first_=0,count_=0;
};
static_assert(sizeof(HistoryRing)<=4096, "History ring RAM budget");
}
