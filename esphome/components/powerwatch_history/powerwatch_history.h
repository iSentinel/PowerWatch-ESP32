#pragma once

#include "esphome/core/component.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include <atomic>

namespace esphome::powerwatch_history {
class History : public PollingComponent {
 public:
  void set_status(text_sensor::TextSensor *sensor) { status_ = sensor; }
  void setup() override;
  void update() override;

 protected:
  enum class State { starting, recording, no_card, write_error, task_error };
  std::atomic<State> state_{State::starting};
  text_sensor::TextSensor *status_{nullptr};
  void run_();
};
}  // namespace esphome::powerwatch_history
