#pragma once
#include "supervisor_policy.hpp"

namespace powerwatch {

// Log why the chip started (power on, crash, watchdog, our own restart)
// and the reason saved by the previous restart_for() call, if any.
void boot_report();

// Save the reason, wait (see RestartBudget) and restart the chip.
// Use for faults that a fresh boot can fix, not for wrong hardware.
[[noreturn]] void restart_for(RestartReason reason);

// Call once the device has run long enough without faults: resets the
// quick-restart counter and confirms a newly installed OTA image so the
// bootloader does not roll it back.
void mark_boot_healthy();

}  // namespace powerwatch
