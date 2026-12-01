#pragma once
#include "yasno_day.hpp"
#include "schedule_cache.hpp"

namespace powerwatch::schedule {
constexpr std::size_t yasno_max_days=3;
// One coherent, externally qualified publication. Independently revised
// days cannot be merged by treating the newest timestamp as authoritative.
bool normalize_yasno_batch(const YasnoDay* days,std::size_t count,
                           Scope expected,Clock received,Schedule& out);
Update replace_yasno_batch(ScheduleCache& cache,const YasnoDay* days,
                           std::size_t count,Clock received,bool qualified);
}
