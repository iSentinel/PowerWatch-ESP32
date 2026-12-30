#include "powerwatch_history.h"
#include "history_csv.h"
#include "clock_service.hpp"
#include "shelly_worker.hpp"
#include "uptime.hpp"
#include "driver/sdmmc_host.h"
#include "esp_random.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdmmc_cmd.h"
#include <cerrno>
#include <sys/stat.h>

namespace esphome::powerwatch_history {
namespace {
constexpr char ROOT[] = "/pwsd";
constexpr char DIRECTORY[] = "/pwsd/PWATCH";

sdmmc_card_t *mount_card() {
  sdmmc_host_t host = SDMMC_HOST_DEFAULT();
  host.max_freq_khz = 10000;
  sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
  // Waveshare ESP32-S3-LCD-1.47 non-touch. Separate from the SPI display.
  slot.width = 4;
  slot.clk = GPIO_NUM_14;
  slot.cmd = GPIO_NUM_15;
  slot.d0 = GPIO_NUM_16;
  slot.d1 = GPIO_NUM_18;
  slot.d2 = GPIO_NUM_17;
  slot.d3 = GPIO_NUM_21;
  slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
  esp_vfs_fat_sdmmc_mount_config_t config{};
  config.format_if_mount_failed = false;
  config.max_files = 1;
  sdmmc_card_t *card = nullptr;
  if (esp_vfs_fat_sdmmc_mount(ROOT, &host, &slot, &config, &card) != ESP_OK) return nullptr;
  return card;
}

bool save(const Record &row) {
  if (mkdir(DIRECTORY, 0755) != 0 && errno != EEXIST) return false;
  char path[40];
  std::snprintf(path, sizeof(path), "%s/%s", DIRECTORY, row.file);
  auto *file = std::fopen(path, "a+");
  if (!file) return false;
  const bool ok = append_row(file, row.line);
  return std::fclose(file) == 0 && ok;
}
}  // namespace

void History::setup() {
  auto worker = [](void *arg) { static_cast<History *>(arg)->run_(); };
  if (xTaskCreate(worker, "pw_history", 8192, this, 1, nullptr) != pdPASS)
    state_ = State::task_error;
  update();
}

// The worker owns the card for the lifetime of the board. Never wait for
// media, network access or a full filesystem on ESPHome's main thread.
void History::run_() {
  const unsigned boot = esp_random();
  sdmmc_card_t *card = nullptr;
  Cadence cadence;
  for (;;) {
    const auto sample = powerwatch::shelly_worker_snapshot();
    const auto now = powerwatch::uptime_ms();
    const bool synced = powerwatch::clock_plausible();
    Record row;
    if (encode(row, sample, synced ? std::time(nullptr) : 0, boot, now) &&
        cadence.due(now, row.state, synced)) {
      if (!card) card = mount_card();
      const bool ok = card && save(row);
      state_ = ok ? State::recording : (card ? State::write_error : State::no_card);
      if (card && !ok) {
        esp_vfs_fat_sdcard_unmount(ROOT, card);
        card = nullptr;
      }
      cadence.finish(powerwatch::uptime_ms(), row.state, synced, ok);
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void History::update() {
  static constexpr const char *names[] = {"starting", "recording", "mount failed", "write failed", "task failed"};
  const auto *name = names[static_cast<unsigned>(state_.load())];
  if (status_->state != name) status_->publish_state(name);
}
}  // namespace esphome::powerwatch_history
