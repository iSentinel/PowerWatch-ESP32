#include "geek_storage.hpp"
#include "board.hpp"
#include "driver/sdmmc_host.h"
#include "driver/sdmmc_default_configs.h"
#include "sdmmc_cmd.h"

namespace powerwatch::geek {
SdProbe probe_sd() {
    SdProbe probe{};
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = 10000;
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 1;
    slot.clk = static_cast<gpio_num_t>(board::sd_clk);
    slot.cmd = static_cast<gpio_num_t>(board::sd_cmd);
    slot.d0 = static_cast<gpio_num_t>(board::sd_d0);
    slot.d1 = static_cast<gpio_num_t>(board::sd_d1);
    slot.d2 = static_cast<gpio_num_t>(board::sd_d2);
    slot.d3 = static_cast<gpio_num_t>(board::sd_d3);
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    probe.result = sdmmc_host_init();
    if (probe.result != ESP_OK) return probe;
    probe.result = sdmmc_host_init_slot(host.slot, &slot);
    if (probe.result == ESP_OK) {
        sdmmc_card_t card{};
        probe.result = sdmmc_card_init(&host, &card);
        if (probe.result == ESP_OK) {
            probe.capacity_bytes = static_cast<std::uint64_t>(card.csd.capacity)
                                   * card.csd.sector_size;
        }
    }
    probe.deinit_result = sdmmc_host_deinit();
    return probe;
}
}
