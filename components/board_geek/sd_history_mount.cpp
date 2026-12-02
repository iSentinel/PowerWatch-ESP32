#include "sd_history_mount.hpp"
#include "board.hpp"
#include "driver/sdmmc_host.h"
#include "driver/sdmmc_default_configs.h"
#include "esp_vfs_fat.h"

namespace powerwatch::geek {
namespace {
// Only one physical mount attempt per boot, even with a new owner.
// The board storage bus must already be released by the metadata probe.
bool claimed=false;
}
bool SdHistoryMount::Driver::mount_existing() {
    if (claimed || card) return false;
    claimed=true;
    sdmmc_host_t host=SDMMC_HOST_DEFAULT();
    host.max_freq_khz=10000;
    sdmmc_slot_config_t slot=SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width=1;
    slot.clk=static_cast<gpio_num_t>(board::sd_clk);
    slot.cmd=static_cast<gpio_num_t>(board::sd_cmd);
    slot.d0=static_cast<gpio_num_t>(board::sd_d0);
    slot.d1=static_cast<gpio_num_t>(board::sd_d1);
    slot.d2=static_cast<gpio_num_t>(board::sd_d2);
    slot.d3=static_cast<gpio_num_t>(board::sd_d3);
    slot.flags|=SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    esp_vfs_fat_mount_config_t config{};
    config.format_if_mount_failed=false;
    config.max_files=2;
    config.allocation_unit_size=0;
    config.disk_status_check_enable=true;
    config.use_one_fat=false;
    sdmmc_card_t* mounted=nullptr;
    if (esp_vfs_fat_sdmmc_mount(path,&host,&slot,&config,&mounted)!=ESP_OK ||
        !mounted) return false;
    card=mounted;
    return true;
}

bool SdHistoryMount::Driver::unmount() {
    if (!card) return false;
    auto* previous=card;
    card=nullptr; // SDK may release resources even on failure; never retry.
    return esp_vfs_fat_sdcard_unmount(path,previous)==ESP_OK;
}

bool SdHistoryMount::begin(bool opt_in,const SdProbe& probe) {
    return lifecycle_.begin(opt_in,probe.result==ESP_OK &&
                            probe.deinit_result==ESP_OK && probe.capacity_bytes!=0);
}

bool SdHistoryMount::end(bool all_files_closed) {
    return lifecycle_.end(all_files_closed);
}
}
