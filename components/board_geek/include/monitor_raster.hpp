#pragma once
#include "monitor_model.hpp"
#include <cstddef>
#include <cstdint>

namespace powerwatch::geek {
inline constexpr int monitor_width = 135;
inline constexpr int monitor_height = 240;
inline constexpr int monitor_band_rows = 8;

// RGB565 stripe only; no allocation or access outside the supplied span.
bool render_monitor_band(const MonitorModel& model, int y, int rows,
                         std::uint16_t* pixels, std::size_t capacity);
}
