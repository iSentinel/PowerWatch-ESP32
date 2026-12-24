#pragma once
#include "esp_err.h"

namespace powerwatch {
// Start the task that watches modules which stop themselves after an
// uncertain error. If one stays stopped past the grace period, the task
// restarts the device; after a long healthy run it confirms the boot.
// expect_shelly: the local monitor runs, so the boot is confirmed only
// after the first good Shelly reading (this also proves Wi-Fi works).
esp_err_t start_supervisor(bool expect_shelly);
}
