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
    std::size_t size() const { return count_; }
private:
    std::array<HistoryPoint,report_max_samples> points_{};
    IPv4 meter_{};
    std::uint64_t boot_=0,last_now_=0;
    std::size_t first_=0,count_=0;
};
}
