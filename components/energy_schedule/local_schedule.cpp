#include "local_schedule.hpp"

namespace powerwatch::schedule {
bool normalize_local(const LocalFeed& f,Scope expected,Clock received,Schedule& out) {
    out={};
    std::int64_t from=0,until=0;
    if(!valid_scope(expected) || !(f.scope==expected) || !received.trusted ||
        f.count>max_intervals || (f.count && !f.intervals) ||
        !kyiv_to_utc(f.valid_from,from) || !kyiv_to_utc(f.valid_until,until))
        return false;
    std::array<Interval,max_intervals> intervals{};
    for(std::size_t i=0;i<f.count;++i) {
        const auto& local=f.intervals[i];
        auto& utc=intervals[i];
        if(!kyiv_to_utc(local.begin,utc.begin) || !kyiv_to_utc(local.end,utc.end))
            return false;
        utc.slot=local.slot;
    }
    return normalize({f.scope,f.mode,f.published,from,until,intervals.data(),f.count},
                     expected,received,out);
}
}
