#pragma once
#include "energy_schedule.hpp"
#include "kyiv_time.hpp"

namespace powerwatch::schedule {
// Provider-neutral civil-time intermediate format. Not an external API.
struct LocalInterval {
    KyivLocal begin{},end{};
    Slot slot=Slot::unknown;
};
struct LocalFeed {
    Scope scope{};
    Mode mode=Mode::unknown;
    // Publication comes from independently normalized source metadata.
    std::int64_t published=0;
    KyivLocal valid_from{},valid_until{};
    const LocalInterval* intervals=nullptr;
    std::size_t count=0;
};
// Full civil dates, explicit fold offsets where necessary. No inference
// of missing intervals, implicit end-of-day or provider identity.
bool normalize_local(const LocalFeed& feed,Scope expected,Clock received,Schedule& out);
}
