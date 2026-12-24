#pragma once
#include "kyiv_time.hpp"
#include "monitor_model.hpp"
#include <cstdio>

namespace powerwatch {
// Remembers when the shown power state began, for the "з 14:05" line.
// "No power" and "probably no power" count as one state. Unknown or
// pending readings keep the old start time, so a short gap does not reset it.
class StatusSince {
public:
    // unix_now: wall clock in seconds, 0 when it is not set yet.
    // Returns the start of the current state, 0 when it is not known.
    std::int64_t update(MonitorStatus status, std::int64_t unix_now) {
        const auto group = group_of(status);
        if (group == Group::none) return since_;
        if (group != group_) {
            group_ = group;
            since_ = unix_now;  // 0 if the clock is not set yet
        }
        return since_;
    }

private:
    enum class Group { none, on, partial, off };
    static Group group_of(MonitorStatus status) {
        switch (status) {
        case MonitorStatus::present: return Group::on;
        case MonitorStatus::partial: return Group::partial;
        case MonitorStatus::absent:
        case MonitorStatus::suspected_outage: return Group::off;
        default: return Group::none;
        }
    }
    Group group_ = Group::none;
    std::int64_t since_ = 0;
};

// Kyiv clock time "14:05"; empty when the time is unknown.
inline std::array<char, 6> kyiv_clock(std::int64_t unix_time) {
    std::array<char, 6> out{};
    schedule::KyivLocal local{};
    if (unix_time > 0 && schedule::utc_to_kyiv(unix_time, local))
        std::snprintf(out.data(), out.size(), "%02u:%02u", local.hour % 24, local.minute % 60);
    return out;
}
}  // namespace powerwatch
