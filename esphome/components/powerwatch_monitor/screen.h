#pragma once

#include "esphome/components/display/display.h"
#include "esphome/components/font/font.h"

#include "monitor_model.hpp"

namespace esphome::powerwatch_monitor {

// Short Ukrainian name of the power state.
const char *status_text(powerwatch::MonitorStatus status);

// Draws the only page: power state, outage schedule, three voltages, Wi-Fi
// and Telegram. An empty schedule line takes no place on the screen.
// Positions depend on the display size, so both boards use the same code.
void draw_screen(display::Display &it, const powerwatch::MonitorModel &model, const char *schedule,
                 font::Font *small_font, font::Font *large_font);

}  // namespace esphome::powerwatch_monitor
