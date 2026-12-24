#pragma once
#include "esp_err.h"
#include "heartbeat_policy.hpp"

namespace powerwatch {
// Tells how the board feels. Called by the health task, so it must not block.
using HealthSource = HealthSignal (*)();

// Starts the task that sends a signal to Healthchecks.io every 5 minutes, or
// a minute after a failure. uuid: the last part of the ping address. It is a
// secret, is never logged, and must stay in memory.
esp_err_t start_health_worker(std::string_view uuid, HealthSource source);
}  // namespace powerwatch
