#pragma once
#include "history_header.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace powerwatch::management {

constexpr std::size_t history_csv_page_rows=16;
constexpr std::size_t history_csv_capacity=1536;
constexpr char history_csv_header[]=
    "schema,meter_ipv4,boot_id,observed_ms,l1_v,l2_v,l3_v\r\n";

struct HistoryCsvPage {
    std::size_t bytes=0,rows=0,next=0;
    bool complete=false;
};

inline std::size_t history_csv_row(const HistoryScope& scope,
    const HistoryReading& row,char* out,std::size_t cap) {
    if (!out || !cap) return 0;
    out[0]=0;
    if (!valid_history_scope(scope) || !valid_history_record(row)) return 0;
    char volts[3][8]{};
    for (unsigned i=0;i<3;++i) {
        if (row.valid_mask&(1U<<i))
            std::snprintf(volts[i],sizeof(volts[i]),"%u.%u",
                static_cast<unsigned>(row.decivolts[i]/10),
                static_cast<unsigned>(row.decivolts[i]%10));
    }
    const auto n=std::snprintf(out,cap,"1,%u.%u.%u.%u,%llu,%llu,%s,%s,%s\r\n",
        static_cast<unsigned>(scope.meter[0]),static_cast<unsigned>(scope.meter[1]),
        static_cast<unsigned>(scope.meter[2]),static_cast<unsigned>(scope.meter[3]),
        static_cast<unsigned long long>(scope.boot_id),
        static_cast<unsigned long long>(row.observed_ms),
        volts[0],volts[1],volts[2]);
    if (n<0 || static_cast<std::size_t>(n)>=cap) { out[0]=0; return 0; }
    return static_cast<std::size_t>(n);
}

// Caller supplies a stable, exclusive, boot/source-qualified RAM history
// for the entire export. Page offsets are not durable cursors. Each page
// is standalone CSV; no clock conversion, file access or route admission.
template<std::size_t Capacity>
HistoryCsvPage history_csv_page(const VoltageHistory<Capacity>& history,
    const HistoryScope& scope,std::size_t offset,char* out,std::size_t cap) {
    if (!out || !cap) return {};
    out[0]=0;
    if (!valid_history_scope(scope) || offset>history.size() ||
        cap<sizeof(history_csv_header)) return {};
    std::memcpy(out,history_csv_header,sizeof(history_csv_header));
    std::size_t used=sizeof(history_csv_header)-1;
    const auto count=std::min(history_csv_page_rows,history.size()-offset);
    for (std::size_t i=0;i<count;++i) {
        HistoryReading row{};
        if (!history.at(offset+i,row)) { out[0]=0; return {}; }
        const auto n=history_csv_row(scope,row,out+used,cap-used);
        if (!n) { out[0]=0; return {}; }
        used+=n;
    }
    return {used,count,offset+count,offset+count==history.size()};
}

}
