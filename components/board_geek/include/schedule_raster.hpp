#pragma once
#include "monitor_raster.hpp"
#include "schedule_display.hpp"

namespace powerwatch::geek {
struct ScheduleScreen {
    schedule::Provider provider=schedule::Provider::none;
    schedule::DisplayStatus status=schedule::DisplayStatus::unavailable;
    std::array<char,27> interval_end{};
    std::array<schedule::Bucket,schedule::timeline_buckets> slots{};
};
// One synchronous cache owner, one clock sample, no provider/network I/O.
ScheduleScreen schedule_screen(schedule::ScheduleCache& cache,schedule::Clock now);
bool render_schedule_band(const ScheduleScreen& model,int y,int rows,
                          std::uint16_t* pixels,std::size_t capacity);
}
