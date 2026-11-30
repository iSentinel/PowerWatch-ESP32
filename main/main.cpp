#include "board.hpp"
#include "power_state.hpp"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"

extern "C" void app_main() {
    constexpr char tag[] = "powerwatch";
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    uint32_t flash = 0;
    const auto flash_result = esp_flash_get_size(nullptr, &flash);
    const auto psram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(tag, "0.1.0-dev board=%s cores=%d IDF=%s",
             powerwatch::board::name, chip.cores, esp_get_idf_version());
    ESP_LOGI(tag, "flash=%lu psram_heap=%u internal_free=%u",
             static_cast<unsigned long>(flash), static_cast<unsigned>(psram),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
    if (flash_result != ESP_OK || flash != powerwatch::board::flash_bytes ||
        psram == 0 || psram > powerwatch::board::psram_bytes) {
        ESP_LOGE(tag, "Memory profile mismatch; hardware qualification required");
    }
    const auto state = powerwatch::classify({}, 0, 15000, 30.0F);
    ESP_LOGI(tag, "Initial state=%s; integrations disabled",
             state == powerwatch::MainsState::unknown ? "unknown" : "invalid");
}
