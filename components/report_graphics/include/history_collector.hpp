#pragma once
#include "history_measurement.hpp"

namespace powerwatch::graphics {
enum class CollectionResult { disabled, idle, measured, missing, skipped, clock_fault };

// Single synchronous owner. No task, network, persistent I/O or automatic
// activation. Caller supplies a copied snapshot and a trusted boot scope.
class HistoryCollector {
public:
    static constexpr std::uint64_t interval_ms=5000;
    HistoryCollector(const IPv4& meter,std::uint64_t boot,bool opt_in=false)
        : ring_(meter,boot),meter_(meter),boot_(boot),
          enabled_(opt_in && private_target(meter) && boot!=0) {}
    // Gate expensive snapshot capture without advancing the attempt cadence.
    bool ready(std::uint64_t now_ms);
    CollectionResult step(const BoundMeasurement& input,std::uint64_t now_ms,
                          bool admitted);
    bool snapshot(std::uint64_t now_ms,HistoryWindow& out);
    bool project(std::uint64_t now_ms,std::uint64_t max_age_ms,
                 std::uint32_t gap_s,HistoryProjection& out);
    std::size_t size() const { return ring_.size(); }
    bool locked() const { return locked_; }
private:
    bool check_clock(std::uint64_t now_ms);
    HistoryRing ring_;
    IPv4 meter_{};
    std::uint64_t boot_=0,last_now_=0,last_attempt_=0;
    bool enabled_=false,seen_=false,attempted_=false,locked_=false;
};
}
