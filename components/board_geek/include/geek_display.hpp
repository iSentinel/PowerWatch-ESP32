#pragma once
#include "esp_err.h"
#include "monitor_model.hpp"
#include "schedule_raster.hpp"

namespace powerwatch::geek {
// One-shot diagnostic driver. No network, SD or persistent writes.
esp_err_t display_init();
esp_err_t display_pattern();
// Explicit monitor rendering; caller owns the LCD.
esp_err_t display_monitor(const MonitorModel& model);
esp_err_t display_schedule(const ScheduleScreen& model);
esp_err_t backlight_set(bool enabled);
esp_err_t button_init();
bool button_pressed();
}
