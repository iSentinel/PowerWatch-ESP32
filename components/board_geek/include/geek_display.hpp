#pragma once
#include "esp_err.h"

namespace powerwatch::geek {
// One-shot diagnostic driver. No network, SD or persistent writes.
esp_err_t display_init();
esp_err_t display_pattern();
esp_err_t backlight_set(bool enabled);
esp_err_t button_init();
bool button_pressed();
}
