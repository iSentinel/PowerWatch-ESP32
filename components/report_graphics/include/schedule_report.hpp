#pragma once
#include "indexed_png.hpp"
#include "schedule_cache.hpp"

namespace powerwatch::graphics {
constexpr unsigned schedule_width=720,schedule_height=320,schedule_colors=8;
constexpr auto schedule_png_size=indexed_png_size(schedule_width,schedule_height,schedule_colors);
// Independent forecast PNG. Capture from a single cache owner and clock
// sample; the sink must consume bytes synchronously. No delivery authority.
bool schedule_report_png(schedule::ScheduleCache& cache,schedule::Clock now,
                         ByteSink sink,void* context);
}
