#include "history_ring.hpp"
#include <cmath>

namespace powerwatch::graphics {
namespace {
constexpr std::uint64_t max_span_ms=std::uint64_t{report_max_duration_s}*1000;
bool valid(const HistoryPoint& p) {
    for (const auto& phase:p.phases)
        if (phase.valid && (!p.received || !std::isfinite(phase.volts) ||
                           phase.volts<0 || phase.volts>400)) return false;
    return true;
}
}
bool HistoryRing::append(const HistoryPoint& point,std::uint64_t now_ms) {
    if (!private_target(meter_) || !boot_ || point.meter!=meter_ ||
        point.boot!=boot_ || now_ms<last_now_ || point.at_ms>now_ms ||
        now_ms-point.at_ms>15000 || !valid(point)) return false;
    if (count_) {
        const auto previous=points_[(first_+count_-1)%points_.size()].at_ms;
        if (point.at_ms<=previous || point.at_ms-previous<1000) return false;
    }
    while (count_ && (count_==points_.size() ||
           point.at_ms-points_[first_].at_ms>max_span_ms)) {
        first_=(first_+1)%points_.size();
        --count_;
    }
    auto& entry=points_[(first_+count_)%points_.size()];
    entry={};
    entry.at_ms=point.at_ms;
    entry.received=point.received;
    for (unsigned i=0;i<3;++i) {
        entry.volts[i]=point.phases[i].volts;
        if (point.phases[i].valid) entry.valid_mask|=static_cast<std::uint8_t>(1U<<i);
    }
    ++count_;
    last_now_=now_ms;
    return true;
}
bool HistoryRing::snapshot(std::uint64_t now_ms,HistoryWindow& out) const {
    out={};
    if (count_<2 || now_ms<last_now_) return false;
    const auto latest=points_[(first_+count_-1)%points_.size()].at_ms;
    if (latest>now_ms || now_ms-latest>15000) return false;
    for (std::size_t i=0;i<count_;++i) {
        if (!point_at(i,out.points[i])) { out={}; return false; }
    }
    out.count=count_;
    return true;
}
bool HistoryRing::point_at(std::size_t i,HistoryPoint& point) const {
    if (i>=count_) return false;
    const auto& entry=points_[(first_+i)%points_.size()];
    point={meter_,boot_,entry.at_ms,{},entry.received};
    for (unsigned phase=0;phase<3;++phase)
        point.phases[phase]={entry.volts[phase],
            (entry.valid_mask&(1U<<phase))!=0};
    return true;
}
bool HistoryRing::project(std::uint64_t now,std::uint64_t age,
                          std::uint32_t gap,HistoryProjection& out) const {
    if (now<last_now_) { out={}; return false; }
    const auto read=[](const void* context,std::size_t i,HistoryPoint& p) {
        return static_cast<const HistoryRing*>(context)->point_at(i,p);
    };
    return project_history_source(read,this,count_,meter_,boot_,now,age,gap,out);
}
}
