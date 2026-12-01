#include "schedule_cache.hpp"

namespace powerwatch::schedule {
namespace {
bool same_content(const Schedule& a,const Schedule& b) {
    if (!(a.scope==b.scope) || a.mode!=b.mode || a.published!=b.published ||
        a.valid_from!=b.valid_from || a.valid_until!=b.valid_until ||
        a.count!=b.count) return false;
    for(std::size_t i=0;i<a.count;++i) {
        const auto& x=a.intervals[i];
        const auto& y=b.intervals[i];
        if(x.begin!=y.begin || x.end!=y.end || x.slot!=y.slot) return false;
    }
    return true;
}
}
bool ScheduleCache::advance(Clock now) {
    if(locked_) return false;
    if(now.monotonic_ms<last_ms_) {
        visible_=false; locked_=true; return false;
    }
    last_ms_=now.monotonic_ms;
    if(!now.trusted) { visible_=false; return false; }
    return true;
}
Update ScheduleCache::replace(const Feed& feed,Clock received,bool qualified) {
    if(!advance(received)) return locked_?Update::locked:Update::rejected;
    visible_=false;
    Schedule candidate{};
    if(!qualified || !normalize(feed,scope_,received,candidate))
        return Update::rejected;
    if(seen_ && candidate.published<latest_.published) return Update::stale;
    if(seen_ && candidate.published==latest_.published) {
        if(conflict_ || !same_content(candidate,latest_)) {
            conflict_=true; return Update::conflict;
        }
    }
    latest_=candidate; seen_=true; conflict_=false; visible_=true;
    return Update::accepted;
}
Projection ScheduleCache::view(Clock now) {
    if(!advance(now) || !visible_) return {};
    // A clock discontinuity or expired receipt cannot later reappear
    // without a newly qualified response, even if wall time recovers.
    if(now.monotonic_ms-latest_.received.monotonic_ms>refresh_age_ms ||
       now.epoch>=latest_.valid_until ||
       now.epoch>latest_.published+max_horizon_s ||
       now.epoch<latest_.received.epoch-5) {
        visible_=false; return {};
    }
    const auto expected=latest_.received.epoch+
        static_cast<std::int64_t>((now.monotonic_ms-latest_.received.monotonic_ms)/1000);
    if(now.epoch<expected-5 || now.epoch>expected+5) {
        visible_=false; return {};
    }
    return project(latest_,scope_,now);
}
Timeline ScheduleCache::timeline(Clock now) {
    const auto current=view(now);
    if(current.mode!=Mode::scheduled) {
        Timeline out{}; out.mode=current.mode; return out;
    }
    return project_timeline(latest_,scope_,now);
}

}
