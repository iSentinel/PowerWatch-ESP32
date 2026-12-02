#pragma once
#include "voltage_report.hpp"
#include "power_state.hpp"
#include "icmp_packet.hpp"

namespace powerwatch::graphics {
// Caller supplies an immutable, independently observed boot-local history.
// Missing observation is explicit; timestamps are monotonic milliseconds.
struct HistoryPoint {
    IPv4 meter{};
    std::uint64_t boot=0, at_ms=0;
    std::array<Phase,3> phases{};
    bool received=false;
};
struct HistoryProjection {
    std::array<VoltageSample,report_max_samples> samples{};
    std::array<std::uint32_t,report_max_samples> elapsed{};
    std::size_t count=0;
    std::uint32_t gap=0;
    VoltageReport view() const {
        return {samples.data(),count,elapsed.data(),gap};
    }
};
// Synchronous reader: immutable source during projection, no retained pointer.
using HistoryReader = bool (*)(const void*,std::size_t,HistoryPoint&);
bool project_history_source(HistoryReader reader,const void* context,std::size_t count,
                            const IPv4& meter,std::uint64_t boot,std::uint64_t now_ms,
                            std::uint64_t max_age_ms,std::uint32_t gap_s,
                            HistoryProjection& out);
// Pure bounded projection only, no history collection or persistent writes.
bool project_history(const HistoryPoint* points,std::size_t count,
                     const IPv4& meter,std::uint64_t boot,std::uint64_t now_ms,
                     std::uint64_t max_age_ms,std::uint32_t gap_s,
                     HistoryProjection& out);
}
