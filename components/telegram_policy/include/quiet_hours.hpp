#pragma once
#include "kyiv_time.hpp"

namespace powerwatch {
// Hours in Kyiv when a new channel message makes no sound, for example from
// 23:00 to 7:00. The same hour twice turns this off.
struct QuietHours {
    unsigned start = 0;
    unsigned end = 0;

    // False also when the time is not known: a sound is better than a miss.
    bool contains(std::int64_t unix_now) const {
        schedule::KyivLocal local{};
        if (start == end || !schedule::utc_to_kyiv(unix_now, local)) return false;
        if (start < end) return local.hour >= start && local.hour < end;
        return local.hour >= start || local.hour < end;  // over midnight
    }
};
}  // namespace powerwatch
