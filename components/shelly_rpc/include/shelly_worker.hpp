#pragma once
#include "shelly_transport.hpp"
#include "bound_measurement.hpp"

namespace powerwatch {
// One boot-lifetime task, explicit opt-in and mandatory Digest configuration.
// Caller owns initial arguments until return. No NVS activation or auto-start.
esp_err_t start_shelly_worker(const IPv4& target, bool opt_in, ShellyAuth auth);
MeasurementSnapshot shelly_worker_snapshot();
BoundMeasurement bound_shelly_snapshot();
}
