#pragma once
#include "esp_err.h"

namespace powerwatch {
// Single owner. Call only after netif initialization and explicit permission.
// SNTP is unauthenticated; plausible() alone never authorizes TLS dispatch.
esp_err_t start_clock(bool opt_in, bool network_ready);
void stop_clock();
bool clock_plausible();
// Local sampled clock only; no authority or authentication is implied.
struct TimeReading;
bool read_local_time(TimeReading& out);
}
