#pragma once
#include "local_schedule.hpp"

namespace powerwatch::schedule {
// Offline typed intermediate based on observed community descriptions.
// Not a qualified JSON or HTTP API contract.
enum class YasnoStatus { unknown, applies, waiting, emergency };
enum class YasnoSlot { unknown, not_planned, definite };
struct YasnoMinutes {
    unsigned begin=0,end=0;
    YasnoSlot kind=YasnoSlot::unknown;
};
struct YasnoDay {
    Scope scope{};
    YasnoStatus status=YasnoStatus::unknown;
    KyivLocal midnight{};
    KyivLocal next_midnight{};
    std::int64_t published=0;
    const YasnoMinutes* slots=nullptr;
    std::size_t count=0;
};
// Caller resolves exact region/DSO/address or group and publication UTC.
// Ambiguous minute-of-day semantics on DST days reject planned input.
bool normalize_yasno_day(const YasnoDay& day,Scope expected,Clock received,Schedule& out);
}
