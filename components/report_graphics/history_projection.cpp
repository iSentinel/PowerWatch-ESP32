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
bool project_history(const HistoryPoint* points,std::size_t count,
                     const IPv4& meter,std::uint64_t boot,std::uint64_t now_ms,
                     std::uint64_t max_age_ms,std::uint32_t gap_s,
                     HistoryProjection& out) {
    out={};
    if (!points || count<2 || count>report_max_samples || !private_target(meter) ||
        !boot || !max_age_ms || max_age_ms>15000 || !gap_s ||
        gap_s>report_max_duration_s) return false;
    const auto origin=points[0].at_ms;
    const auto latest=points[count-1].at_ms;
    if (latest>now_ms || now_ms-latest>max_age_ms) return false;
    HistoryProjection result{};
    for (std::size_t i=0;i<count;++i) {
        const auto& p=points[i];
        if (!valid_point(p,meter,boot,now_ms,origin) ||
            !sample(p,result.samples[i])) return false;
        result.elapsed[i]=static_cast<std::uint32_t>((p.at_ms-origin)/1000);
        if (i) {
            if (p.at_ms<=points[i-1].at_ms ||
                result.elapsed[i]<=result.elapsed[i-1]) return false;
            // Do not connect a long gap hidden by second quantization.
            if (p.at_ms-points[i-1].at_ms>std::uint64_t{gap_s}*1000 &&
                result.elapsed[i]-result.elapsed[i-1]<=gap_s) return false;
        }
    }
    result.count=count; result.gap=gap_s;
    if (!valid_voltage_report(result.view())) return false;
    out=result;
    return true;
}
}
