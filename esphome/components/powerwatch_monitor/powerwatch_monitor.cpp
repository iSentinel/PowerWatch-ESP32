#include "powerwatch_monitor.h"

#include <cmath>
#include <ctime>

#include "esphome/core/application.h"
#include "esphome/core/log.h"

#include "clock_service.hpp"
#include "health_ping.hpp"
#include "health_worker.hpp"
#include "hybrid_display.hpp"
#include "ping_worker.hpp"
#include "schedule_worker.hpp"
#include "screen.h"
#include "shelly_worker.hpp"
#include "telegram_worker.hpp"
#include "uptime.hpp"
#include "wifi_station.hpp"

namespace esphome::powerwatch_monitor {

static const char *const TAG = "powerwatch_monitor";

namespace {
// Telegram bot state for the "TG" mark on the screen.
powerwatch::TelegramBadge telegram_badge() {
  switch (powerwatch::telegram_worker_phase()) {
    case powerwatch::TelegramPhase::running:
      return powerwatch::TelegramBadge::working;
    case powerwatch::TelegramPhase::waiting:
      return powerwatch::TelegramBadge::waiting;
    case powerwatch::TelegramPhase::locked:
      return powerwatch::TelegramBadge::locked;
    default:
      return powerwatch::TelegramBadge::off;
  }
}

// Set once before the Healthchecks task starts: the owner wants the bot.
bool telegram_expected = false;

// Called only by the Healthchecks task.
powerwatch::HealthSignal board_health() {
  static powerwatch::TelegramHealth telegram;
  const auto now = powerwatch::uptime_ms();
  return telegram.update(telegram_expected, powerwatch::telegram_worker_phase(),
                         powerwatch::telegram_worker_stuck(now), now);
}

// A new number for every boot. Telegram delivery uses it to tell boots
// apart. Zero means "no boot", so it is skipped.
uint64_t new_boot_id() {
  uint64_t id = 0;
  while (id == 0)
    id = (static_cast<uint64_t>(random_uint32()) << 32) | random_uint32();
  return id;
}
}  // namespace

void PowerWatchMonitor::set_shelly(const powerwatch::IPv4 &ip, const char *device_id, const char *password) {
  this->config_.meter = ip;
  this->auth_ = {device_id, password, true};
}

void PowerWatchMonitor::set_telegram(const char *token, int64_t chat) {
  this->telegram_.token = token;
  this->telegram_.chat = chat;
}

void PowerWatchMonitor::add_telegram_admin(int64_t user) {
  auto &admins = this->telegram_.admins;
  admins.ids[admins.count++] = user;
}

void PowerWatchMonitor::setup() {
  this->config_.enabled = true;
  powerwatch::set_telegram_settings(this->telegram_);
  this->start_schedule_();
  this->start_healthchecks_();
}

void PowerWatchMonitor::dump_config() {
  const auto &shelly = this->config_.meter;
  const auto &reference = this->config_.reference;
  ESP_LOGCONFIG(TAG,
                "PowerWatch monitor:\n"
                "  Shelly: %u.%u.%u.%u\n"
                "  Reference device: %u.%u.%u.%u\n"
                "  Normal voltage: %.0f-%.0f V\n"
                "  Outage group: %s\n"
                "  Healthchecks: %s\n"
                "  Telegram: %s, admins: %u",
                shelly[0], shelly[1], shelly[2], shelly[3], reference[0], reference[1], reference[2], reference[3],
                this->config_.limits.low, this->config_.limits.high,
                this->outage_group_[0] ? this->outage_group_ : "none", this->healthchecks_uuid_[0] ? "on" : "off",
                this->telegram_.token.empty() ? "off" : "on", static_cast<unsigned>(this->telegram_.admins.count));
  if (!powerwatch::installation_confirmed(this->config_))
    ESP_LOGW(TAG, "Installation is not confirmed: power cut detection and Telegram are off");
}

void PowerWatchMonitor::update() {
  if (!this->monitor_started_)
    this->start_monitor_();
  if (this->monitor_started_ && !this->telegram_started_)
    this->start_telegram_();
  const auto measurement = powerwatch::bound_shelly_snapshot();
  this->refresh_model_(measurement);
  this->refresh_schedule_();
  this->publish_(measurement);
  this->supervise_(measurement);
}

// Both devices must be in the same local network as the board.
void PowerWatchMonitor::start_monitor_() {
  if (!powerwatch::station_ready())
    return;
  if (!powerwatch::station_local_target(this->config_.meter) ||
      !powerwatch::station_local_target(this->config_.reference)) {
    this->status_set_warning(LOG_STR("Shelly and the reference device must be in the network of the board"));
    return;
  }
  this->status_clear_warning();
  this->monitor_started_ = true;  // the workers run until the next restart
  const auto ping = powerwatch::start_paired_ping_worker(this->config_.meter, this->config_.reference, true);
  const auto shelly = powerwatch::start_shelly_worker(this->config_.meter, true, this->auth_);
  if (ping != ESP_OK || shelly != ESP_OK) {
    ESP_LOGE(TAG, "Start failed: ping %s, Shelly %s", esp_err_to_name(ping), esp_err_to_name(shelly));
    this->mark_failed();
  }
}

// The schedule is a forecast from the internet. It is only shown, and never
// changes the power state.
void PowerWatchMonitor::start_schedule_() {
  if (this->outage_group_[0] == '\0')
    return;
  const auto result = powerwatch::start_schedule_worker(this->outage_group_);
  if (result != ESP_OK)
    ESP_LOGE(TAG, "Schedule start failed: %s", esp_err_to_name(result));
}

void PowerWatchMonitor::start_healthchecks_() {
  if (this->healthchecks_uuid_[0] == '\0')
    return;
  telegram_expected = this->telegram_wanted_();
  const auto result = powerwatch::start_health_worker(this->healthchecks_uuid_, board_health);
  if (result != ESP_OK)
    ESP_LOGE(TAG, "Healthchecks start failed: %s", esp_err_to_name(result));
}

void PowerWatchMonitor::refresh_schedule_() {
  this->schedule_line_.fill('\0');
  if (powerwatch::clock_plausible())
    powerwatch::schedule::plan_line(powerwatch::schedule_snapshot(), std::time(nullptr), this->schedule_line_);
}

// Nothing is posted until the owner has confirmed the installation.
bool PowerWatchMonitor::telegram_wanted_() const {
  return powerwatch::installation_confirmed(this->config_) && !this->telegram_.token.empty();
}

// Telegram needs the real time: secure connections check certificate dates.
void PowerWatchMonitor::start_telegram_() {
  if (!this->telegram_wanted_() || !powerwatch::clock_plausible())
    return;
  this->telegram_started_ = true;
  const auto result =
      powerwatch::start_telegram_worker(this->config_, new_boot_id(), true, powerwatch::clock_plausible,
                                        {powerwatch::schedule_message, powerwatch::schedule_notice},
                                        this->channel_times_);
  if (result != ESP_OK)
    ESP_LOGE(TAG, "Telegram start failed: %s", esp_err_to_name(result));
}

void PowerWatchMonitor::refresh_model_(const powerwatch::BoundMeasurement &measurement) {
  const int64_t unix_now = powerwatch::clock_plausible() ? static_cast<int64_t>(std::time(nullptr)) : 0;
  auto config = this->config_;
  config.limits = powerwatch::limits_in_use(config.limits);
  auto model = powerwatch::hybrid_display_model(config, measurement, powerwatch::paired_ping_snapshot(),
                                                powerwatch::uptime_ms(), powerwatch::station_ready());
  model.since = powerwatch::kyiv_clock(this->since_.update(model.status, unix_now));
  model.telegram = telegram_badge();
  this->model_ = model;
}

// A missing reading is published as "unknown", never as zero volts.
void PowerWatchMonitor::publish_(const powerwatch::BoundMeasurement &measurement) {
  const auto &reading = measurement.snapshot.observation;
  const uint64_t reading_ms = reading.received ? reading.observed_ms : 0;
  if (reading_ms != this->published_ms_) {
    this->published_ms_ = reading_ms;
    for (size_t i = 0; i < this->voltages_.size(); i++) {
      const auto &phase = reading.phases[i];
      if (this->voltages_[i] != nullptr)
        this->voltages_[i]->publish_state(reading.received && phase.valid ? phase.volts : NAN);
    }
  }
  const char *state = status_text(this->model_.status);
  if (this->power_state_ != nullptr && this->power_state_->state != state)
    this->power_state_->publish_state(state);
}

// The Shelly task stops for good after an uncertain error, and a network call
// can freeze. Only a restart helps then.
void PowerWatchMonitor::supervise_(const powerwatch::BoundMeasurement &measurement) {
  const auto now = powerwatch::uptime_ms();
  this->shelly_seen_ |= measurement.snapshot.observation.received;
  powerwatch::ModuleHealth health;
  health.shelly_latched = measurement.snapshot.locked;
  health.shelly_seen = this->shelly_seen_;
  health.telegram_stuck = powerwatch::telegram_worker_stuck(now);
  auto reason = powerwatch::RestartReason::none;
  switch (this->supervisor_.step(health, now, reason)) {
    case powerwatch::SupervisorVerdict::healthy:
      ESP_LOGI(TAG, "Working normally: Shelly answers");
      this->on_healthy_.call();
      break;
    case powerwatch::SupervisorVerdict::restart:
      ESP_LOGE(TAG, "Restart: %s", powerwatch::restart_reason_name(reason));
      App.safe_reboot();
      break;
    default:
      break;
  }
}

}  // namespace esphome::powerwatch_monitor
