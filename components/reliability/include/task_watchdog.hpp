#pragma once
#include "esp_err.h"
#include "esp_log.h"
#include "esp_task_wdt.h"

namespace powerwatch {

// Adds the calling task to the ESP-IDF task watchdog for the lifetime of
// this object. Call feed() at least once per CONFIG_ESP_TASK_WDT_TIMEOUT_S
// seconds, otherwise the watchdog resets the chip.
// Create and destroy the object in the same task.
class TaskWatchdog {
public:
    TaskWatchdog() : added_(esp_task_wdt_add(nullptr) == ESP_OK) {
        if (!added_) ESP_LOGW("pw_watchdog", "task not added to watchdog");
    }
    ~TaskWatchdog() {
        if (added_) esp_task_wdt_delete(nullptr);
    }
    TaskWatchdog(const TaskWatchdog&) = delete;
    TaskWatchdog& operator=(const TaskWatchdog&) = delete;

    void feed() const {
        if (added_) esp_task_wdt_reset();
    }

private:
    bool added_;
};

}  // namespace powerwatch
