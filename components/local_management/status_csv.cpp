#include "status_csv.hpp"
#include "status_fields.hpp"
#include <cstdio>

namespace powerwatch::management {
namespace {
using namespace detail;
constexpr char header[]=
    "schema,uptime_ms,network_ready,supply,l1_v,l2_v,l3_v,telegram,healthchecks,"
    "internal_free_b,internal_min_b,internal_largest_b,psram_free_b,"
    "forecast_mode,forecast_slot,forecast_interval_end_utc";
void voltage(std::uint16_t v,char (&out)[8]) {
    if(v<=4000) std::snprintf(out,sizeof(out),"%u.%u",
        static_cast<unsigned>(v/10),static_cast<unsigned>(v%10));
}
void memory(const ResourceSnapshot& r,std::uint64_t now,char (&out)[4][16]) {
    if(!valid_resources(r,now)) return;
    const std::uint32_t counts[]{r.internal_free,r.internal_min,
        r.internal_largest,r.psram_free};
    for(unsigned i=0;i<4;++i)
        std::snprintf(out[i],sizeof(out[i]),"%lu",static_cast<unsigned long>(counts[i]));
}
}
std::size_t status_csv(const DeviceStatus& s,char* out,std::size_t cap) {
    if(!out || !cap) return 0;
    out[0]=0;
    char volts[3][8]{},resources[4][16]{},end[24]{};
    for(unsigned i=0;i<3;++i) voltage(s.network?s.voltage[i]:no_voltage,volts[i]);
    memory(s.resources,s.uptime_ms,resources);
    if(detail::valid_interval_end(s))
        std::snprintf(end,sizeof(end),"%lld",static_cast<long long>(s.forecast_interval_end));
    const auto n=std::snprintf(out,cap,
        "%s\r\n1,%llu,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\r\n",
        header,static_cast<unsigned long long>(s.uptime_ms),s.network?"true":"false",
        supply(s.network?s.supply:Supply::unknown),volts[0],volts[1],volts[2],
        service(s.telegram),service(s.healthchecks),resources[0],resources[1],
        resources[2],resources[3],mode(s.forecast_mode),slot(detail::forecast_slot(s)),end);
    if(n<0 || static_cast<std::size_t>(n)>=cap) { out[0]=0; return 0; }
    return static_cast<std::size_t>(n);
}
}
