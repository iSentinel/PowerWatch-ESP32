#pragma once

namespace powerwatch::board {
inline constexpr char name[] = "waveshare_s3_geek";
inline constexpr unsigned flash_bytes = 16U * 1024U * 1024U;
inline constexpr unsigned psram_bytes = 2U * 1024U * 1024U;
inline constexpr int lcd_width = 135, lcd_height = 240;
inline constexpr int lcd_sck = 12, lcd_mosi = 11, lcd_cs = 10;
inline constexpr int lcd_dc = 8, lcd_reset = 9, lcd_backlight = 7;
inline constexpr int boot_button = 0;
inline constexpr int sd_clk = 36, sd_cmd = 35, sd_d0 = 37;
inline constexpr int sd_d1 = 33, sd_d2 = 38, sd_d3 = 34;
}
