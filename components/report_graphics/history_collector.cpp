#include "history_collector.hpp"

namespace powerwatch::graphics {
bool HistoryCollector::check_clock(std::uint64_t now_ms) {
    if (locked_ || (seen_ && now_ms<last_now_)) {
        locked_=true;
        return false;
    }
    seen_=true;
    last_now_=now_ms;
    return true;
}

bool HistoryCollector::ready(std::uint64_t now_ms) {
    return enabled_ && check_clock(now_ms) &&
        (!attempted_ || now_ms-last_attempt_>=interval_ms);
}

CollectionResult HistoryCollector::step(const BoundMeasurement& input,
                                        std::uint64_t now_ms,bool admitted) {
    if (!enabled_) return CollectionResult::disabled;
    if (!check_clock(now_ms)) return CollectionResult::clock_fault;
    if (attempted_ && now_ms-last_attempt_<interval_ms) return CollectionResult::idle;
    attempted_=true;
    last_attempt_=now_ms;
    HistoryPoint point{};
    if (!history_point(input,meter_,boot_,now_ms,admitted,point) || !point.received) {
        // A collection gap, not an inferred observation or measured outage.
        point={meter_,boot_,now_ms,{},false};
    }
    if (!ring_.append(point,now_ms)) return CollectionResult::skipped;
    return point.received?CollectionResult::measured:CollectionResult::missing;
}

bool HistoryCollector::snapshot(std::uint64_t now_ms,HistoryWindow& out) {
    if (!enabled_ || !check_clock(now_ms)) {
        out={};
        return false;
    }
    return ring_.snapshot(now_ms,out);
}
bool HistoryCollector::project(std::uint64_t now,std::uint64_t age,
                               std::uint32_t gap,HistoryProjection& out) {
    if (!enabled_ || !check_clock(now)) { out={}; return false; }
    return ring_.project(now,age,gap,out);
}
}
