#include "geek_display.hpp"
#include "board.hpp"
#include "monitor_raster.hpp"

#include <algorithm>
#include <cstdint>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace powerwatch::geek {
namespace {
constexpr char tag[] = "geek_display";
constexpr auto bus = SPI2_HOST;
constexpr int rows = 8;
constexpr int width = board::lcd_width;
constexpr int height = board::lcd_height;
static_assert(width == monitor_width && height == monitor_height && rows == monitor_band_rows);
DMA_ATTR static std::uint16_t pixels[width * rows];
static StaticSemaphore_t done_storage;
static SemaphoreHandle_t done = nullptr;
static esp_lcd_panel_handle_t panel = nullptr;
static bool ready = false;

bool transfer_done(esp_lcd_panel_io_handle_t,
                   esp_lcd_panel_io_event_data_t*, void* context) {
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(static_cast<SemaphoreHandle_t>(context), &wake);
    return wake == pdTRUE;
}

esp_err_t init_spi() {
    spi_bus_config_t config{};
    config.mosi_io_num = board::lcd_mosi;
    config.miso_io_num = -1;
    config.sclk_io_num = board::lcd_sck;
    config.quadwp_io_num = -1;
    config.quadhd_io_num = -1;
    config.data4_io_num = config.data5_io_num = -1;
    config.data6_io_num = config.data7_io_num = -1;
    config.max_transfer_sz = sizeof(pixels);
    return spi_bus_initialize(bus, &config, SPI_DMA_CH_AUTO);
}

esp_err_t init_panel() {
    esp_lcd_panel_io_handle_t io = nullptr;
    esp_lcd_panel_io_spi_config_t config{};
    config.cs_gpio_num = board::lcd_cs;
    config.dc_gpio_num = board::lcd_dc;
    config.spi_mode = 0;
    config.pclk_hz = 10 * 1000 * 1000;
    config.trans_queue_depth = 1;
    config.on_color_trans_done = transfer_done;
    config.user_ctx = done;
    config.lcd_cmd_bits = 8;
    config.lcd_param_bits = 8;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi(bus, &config, &io), tag, "io");
    esp_lcd_panel_dev_config_t dev{};
    dev.reset_gpio_num = board::lcd_reset;
    dev.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    dev.data_endian = LCD_RGB_DATA_ENDIAN_LITTLE;
    dev.bits_per_pixel = 16;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st7789(io, &dev, &panel), tag, "panel");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), tag, "reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), tag, "init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(panel, 52, 40), tag, "gap");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(panel, true), tag, "invert");
    return esp_lcd_panel_disp_on_off(panel, true);
}
}

esp_err_t backlight_set(bool enabled) {
    return gpio_set_level(static_cast<gpio_num_t>(board::lcd_backlight),
                          enabled ? 1 : 0);
}

esp_err_t display_init() {
    if (done != nullptr) return ESP_ERR_INVALID_STATE;
    gpio_config_t cfg{};
    cfg.pin_bit_mask = 1ULL << board::lcd_backlight;
    cfg.mode = GPIO_MODE_OUTPUT;
    ESP_RETURN_ON_ERROR(gpio_config(&cfg), tag, "backlight GPIO");
    ESP_RETURN_ON_ERROR(backlight_set(false), tag, "backlight off");
    done = xSemaphoreCreateBinaryStatic(&done_storage);
    if (!done) return ESP_ERR_NO_MEM;
    ESP_RETURN_ON_ERROR(init_spi(), tag, "SPI");
    ESP_RETURN_ON_ERROR(init_panel(), tag, "LCD");
    ready = true;
    return ESP_OK;
}

esp_err_t display_pattern() {
    if (!ready) return ESP_ERR_INVALID_STATE;
    constexpr std::uint16_t colors[] = {0xf800, 0x07e0, 0x001f,
                                        0xffff, 0x0000};
    for (int y = 0; y < height; y += rows) {
        const int count = std::min(rows, height - y);
        for (int r = 0; r < count; ++r) {
            const auto color = colors[(y + r) * 5 / height];
            for (int x = 0; x < width; ++x) {
                const bool border = x == 0 || x == width - 1 ||
                                    y + r == 0 || y + r == height - 1;
                pixels[r * width + x] = border ? 0xffe0 : color;
            }
        }
        const auto result = esp_lcd_panel_draw_bitmap(
            panel, 0, y, width, y + count, pixels);
        if (result != ESP_OK || xSemaphoreTake(done, pdMS_TO_TICKS(500)) != pdTRUE) {
            ready = false;  // Never reuse DMA buffer after an uncertain transfer.
            return result == ESP_OK ? ESP_ERR_TIMEOUT : result;
        }
    }
    return backlight_set(true);
}

namespace {
template<class Model,class Render>
esp_err_t display_bands(const Model& model,Render render) {
    if (!ready) return ESP_ERR_INVALID_STATE;
    for (int y = 0; y < height; y += rows) {
        const int count = std::min(rows, height-y);
        if (!render(model,y,count,pixels,width*rows))
            return ESP_ERR_INVALID_ARG;
        const auto result = esp_lcd_panel_draw_bitmap(panel,0,y,width,y+count,pixels);
        if (result != ESP_OK || xSemaphoreTake(done,pdMS_TO_TICKS(500)) != pdTRUE) {
            ready = false;
            return result == ESP_OK ? ESP_ERR_TIMEOUT : result;
        }
    }
    return ESP_OK;
}

}
esp_err_t display_monitor(const MonitorModel& model) {
    return display_bands(model,render_monitor_band);
}
esp_err_t display_schedule(const ScheduleScreen& model) {
    return display_bands(model,render_schedule_band);
}

esp_err_t button_init() {
    gpio_config_t cfg{};
    cfg.pin_bit_mask = 1ULL << board::boot_button;
    cfg.mode = GPIO_MODE_INPUT;
    cfg.pull_up_en = GPIO_PULLUP_ENABLE;
    return gpio_config(&cfg);
}

bool button_pressed() {
    return gpio_get_level(static_cast<gpio_num_t>(board::boot_button)) == 0;
}
}
