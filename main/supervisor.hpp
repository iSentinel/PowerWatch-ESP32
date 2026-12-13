#pragma once
#include "esp_err.h"

namespace powerwatch {
// Start the task that watches modules which stop themselves after an
// uncertain error. If one stays stopped past the grace period, the task
// restarts the device; after a long healthy run it confirms the boot.
esp_err_t start_supervisor();
}
