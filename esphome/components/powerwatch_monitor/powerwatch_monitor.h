#pragma once

#include <array>
#include <cstdint>

#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

// Shared modules of the native firmware (esphome/idf/powerwatch_shared).
#include "hybrid_monitor.hpp"
#include "monitor_model.hpp"
#include "monitor_since.hpp"
#include "outage_plan.hpp"
#include "shelly_transport.hpp"
#include "supervisor_policy.hpp"
#include "telegram_settings.hpp"
#include "telegram_worker.hpp"

namespace esphome::powerwatch_monitor {

// Connects the shared modules to ESPHome. Shelly, ping and Telegram each run
// in their own task, so a silent Shelly never blocks the screen or updates.
class PowerWatchMonitor : public PollingComponent {
 public:
  void set_shelly(const powerwatch::IPv4 &ip, const char *device_id, const char *password);
  void set_reference(const powerwatch::IPv4 &ip) { this->config_.reference = ip; }
  // What the owner has confirmed about the installation, see the README.
  void set_installation(bool direct_mains_verified, bool reference_independent) {
    this->config_.direct_mains_verified = direct_mains_verified;
    this->config_.reference_independent = reference_independent;
  }
  void set_voltage_limits(float low, float high) {
    this->config_.limits.low = low;
    this->config_.limits.high = high;
  }
  void set_outage_group(const char *group) { this->outage_group_ = group; }
  void set_healthchecks(const char *uuid) { this->healthchecks_uuid_ = uuid; }
  void set_telegram(const char *token, int64_t chat);
  void add_telegram_admin(int64_t user);
  void set_quiet_hours(unsigned start, unsigned end) { this->channel_times_.quiet = {start, end}; }
  void set_day_report(int minute) { this->channel_times_.report_minute = minute; }
  void set_voltage_sensor(size_t phase, sensor::Sensor *sensor) { this->voltages_[phase] = sensor; }
  void set_power_state_sensor(text_sensor::TextSensor *sensor) { this->power_state_ = sensor; }
  template<typename F> void add_on_healthy_callback(F &&callback) { this->on_healthy_.add(std::forward<F>(callback)); }

  void setup() override;
  void update() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }

  // What the screen shows right now.
  const powerwatch::MonitorModel &model() const { return this->model_; }
  const char *schedule_line() const { return this->schedule_line_.data(); }

 protected:
  void start_monitor_();
  bool telegram_wanted_() const;
  void start_telegram_();
  void start_schedule_();
  void start_healthchecks_();
  void refresh_schedule_();
  void refresh_model_(const powerwatch::BoundMeasurement &measurement);
  void publish_(const powerwatch::BoundMeasurement &measurement);
  void supervise_(const powerwatch::BoundMeasurement &measurement);

  powerwatch::HybridConfig config_{};
  powerwatch::ShellyAuth auth_{};
  powerwatch::TelegramSettings telegram_{};
  powerwatch::ChannelTimes channel_times_{};
  powerwatch::MonitorModel model_{};
  powerwatch::schedule::PlanLine schedule_line_{};
  powerwatch::StatusSince since_;
  powerwatch::SupervisorPolicy supervisor_;
  std::array<sensor::Sensor *, 3> voltages_{};
  text_sensor::TextSensor *power_state_{nullptr};
  LazyCallbackManager<void()> on_healthy_;
  uint64_t published_ms_{0};  // time of the last published reading, 0 = none
  const char *outage_group_{""};
  const char *healthchecks_uuid_{""};
  bool monitor_started_{false};
  bool telegram_started_{false};
  bool shelly_seen_{false};
};

}  // namespace esphome::powerwatch_monitor
