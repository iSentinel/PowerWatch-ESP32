#pragma once
#include "history_projection.hpp"

namespace powerwatch::graphics {
constexpr std::uint64_t minute_ms=60000;
struct PhaseMinute {
    std::uint16_t minimum=missing_voltage, maximum=missing_voltage;
    std::uint32_t sum=0;
    std::uint16_t count=0;
};
struct MinuteAggregate {
    std::uint64_t start_ms=0;
    std::array<PhaseMinute,3> phases{};
    std::uint16_t points=0, missing=0;
};
enum class AggregateResult { rejected, accepted, closed };

// One boot-local scope. Closed nonempty intervals are returned only on
// the next accepted point. Empty intervals are not invented. No I/O.
class MinuteAggregator {
public:
    MinuteAggregator(const IPv4& meter,std::uint64_t boot) : meter_(meter),boot_(boot) {}
    MinuteAggregator(const MinuteAggregator&)=delete;
    MinuteAggregator& operator=(const MinuteAggregator&)=delete;
    AggregateResult append(const HistoryPoint& point,MinuteAggregate& closed);
    bool current(MinuteAggregate& out) const;
private:
    IPv4 meter_{};
    std::uint64_t boot_=0,last_=0;
    MinuteAggregate active_{};
    bool seen_=false;
};
}
