#include "history_projection.hpp"
#include <cmath>

namespace powerwatch::graphics {
namespace {
bool sample(const HistoryPoint& point,VoltageSample& result) {
    result.fill(missing_voltage);
    for (unsigned i=0;i<3;++i) {
        const auto phase=point.phases[i];
        if (!phase.valid) continue;
        if (!point.received || !std::isfinite(phase.volts) ||
            phase.volts<0 || phase.volts>400) return false;
        result[i]=static_cast<std::uint16_t>(std::lround(phase.volts*10));
    }
    return true;
}
bool valid_point(const HistoryPoint& p,const IPv4& meter,std::uint64_t boot,
                 std::uint64_t now,std::uint64_t origin) {
    return p.meter==meter && p.boot==boot && p.at_ms>=origin && p.at_ms<=now &&
        p.at_ms-origin<=std::uint64_t{report_max_duration_s}*1000;
}
}
namespace {
bool array_point(const void* context,std::size_t i,HistoryPoint& out) {
    out=static_cast<const HistoryPoint*>(context)[i];
    return true;
}
bool build(HistoryReader reader,const void* context,std::size_t count,
           const IPv4& meter,std::uint64_t boot,std::uint64_t now,
           std::uint64_t age,std::uint32_t gap,HistoryProjection& out) {
    HistoryPoint point{};
    std::uint64_t origin=0,previous=0;
    for (std::size_t i=0;i<count;++i) {
        if (!reader(context,i,point)) return false;
        if (!i) origin=point.at_ms;
        if (!valid_point(point,meter,boot,now,origin) ||
            !sample(point,out.samples[i])) return false;
        out.elapsed[i]=static_cast<std::uint32_t>((point.at_ms-origin)/1000);
        if (i && (point.at_ms<=previous || out.elapsed[i]<=out.elapsed[i-1] ||
            (point.at_ms-previous>std::uint64_t{gap}*1000 &&
             out.elapsed[i]-out.elapsed[i-1]<=gap))) return false;
        previous=point.at_ms;
    }
    if (now-previous>age) return false;
    out.count=count; out.gap=gap;
    return valid_voltage_report(out.view());
}
}
bool project_history_source(HistoryReader reader,const void* context,std::size_t count,
                            const IPv4& meter,std::uint64_t boot,std::uint64_t now,
                            std::uint64_t age,std::uint32_t gap,HistoryProjection& out) {
    out={};
    if (!reader || !context || count<2 || count>report_max_samples ||
        !private_target(meter) || !boot || !age || age>15000 || !gap ||
        gap>report_max_duration_s) return false;
    if (!build(reader,context,count,meter,boot,now,age,gap,out)) {
        out={};
        return false;
    }
    return true;
}
bool project_history(const HistoryPoint* points,std::size_t count,
                     const IPv4& meter,std::uint64_t boot,std::uint64_t now_ms,
                     std::uint64_t max_age_ms,std::uint32_t gap_s,
                     HistoryProjection& out) {
    return project_history_source(array_point,points,count,meter,boot,now_ms,
                                  max_age_ms,gap_s,out);
}
}
