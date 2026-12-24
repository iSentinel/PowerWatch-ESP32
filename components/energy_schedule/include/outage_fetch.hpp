#pragma once
#include "outage_plan.hpp"
#include "esp_err.h"
#include <atomic>

namespace powerwatch::schedule {
// Version mark of the file (HTTP ETag), so an unchanged file is not
// downloaded again.
using FileVersion = std::array<char, 96>;

struct FetchResult {
    esp_err_t error = ESP_FAIL;
    int status = 0;          // HTTP status: 200 is a new file, 304 the same file
    bool cleanup_ok = true;  // false: the connection was not released
};

// Downloads the public schedule over HTTPS and reads the days of one group.
// On a new valid file it updates plan and version. On an unchanged file and
// on any error it leaves both as they are. Blocks for up to 30 seconds.
FetchResult fetch_outage_plan(std::string_view group, FileVersion& version, OutagePlan& plan,
                              const std::atomic_bool& cancel);
}  // namespace powerwatch::schedule
