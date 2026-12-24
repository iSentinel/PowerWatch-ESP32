#pragma once
#include "device_report.hpp"

namespace powerwatch {
// Reads the state of the board. Call it from the Telegram task: the unused
// stack in the answer is the one of the calling task.
DeviceFacts device_facts();
}  // namespace powerwatch
