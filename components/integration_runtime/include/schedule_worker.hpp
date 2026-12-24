#pragma once
#include "outage_plan.hpp"
#include "esp_err.h"

namespace powerwatch {
// Starts the task that keeps the outage schedule of one group up to date.
// It asks for a new file every 10 minutes, or a minute after a failure.
// group: the number after "GPV", for example "1.1". Must stay in memory.
esp_err_t start_schedule_worker(std::string_view group);

// Copy of the last valid schedule, empty before the first download. It stays
// after a failed download, because every day in it has its own date.
schedule::OutagePlan schedule_snapshot();

// Schedule for a Telegram message, or an empty text. Only for the Telegram
// task: the text is valid until its next call.
std::string_view schedule_message();

// Message before a planned outage, see outage_notice. None when the schedule
// was not checked for an hour. The same limits as for schedule_message.
schedule::OutageNotice schedule_notice();
}  // namespace powerwatch
