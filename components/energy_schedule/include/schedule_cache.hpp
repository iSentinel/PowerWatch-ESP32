#pragma once
#include "energy_schedule.hpp"

namespace powerwatch::schedule {
enum class Update { accepted, rejected, stale, conflict, locked };

// Single synchronous owner. Admission and exact source/response binding
// belong to a qualified provider adapter, not this in-memory cache.
class ScheduleCache {
public:
    explicit ScheduleCache(Scope scope):scope_(scope) {}
    ScheduleCache(const ScheduleCache&)=delete;
    ScheduleCache& operator=(const ScheduleCache&)=delete;

    Update replace(const Feed& feed,Clock received,bool qualified);
    void invalidate() { visible_=false; }
    Projection view(Clock now);
    Timeline timeline(Clock now);
    Scope scope() const { return scope_; }
    bool locked() const { return locked_; }
private:
    bool advance(Clock now);
    Scope scope_{};
    Schedule latest_{};
    std::uint64_t last_ms_=0;
    bool seen_=false,visible_=false,conflict_=false,locked_=false;
};
}
