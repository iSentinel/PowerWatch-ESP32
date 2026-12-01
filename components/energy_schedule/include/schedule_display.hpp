#pragma once
#include "schedule_cache.hpp"
#include <string_view>

namespace powerwatch::schedule {
enum class DisplayStatus { unavailable, gap, planned_on, planned_off, possible_off, emergency };
struct ScheduleDisplay {
    DisplayStatus status=DisplayStatus::unavailable;
    std::string_view source{};
    std::string_view label="НЕМАЄ ДАНИХ";
    // DD.MM.YYYY HH:MM:SS +HH:MM, always explicit UTC offset.
    std::array<char,27> interval_end{};
};
// Cache is the authority for freshness. No measurement or outage inputs.
ScheduleDisplay schedule_display(ScheduleCache& cache,Clock now);
}
