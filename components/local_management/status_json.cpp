#include "status_json.hpp"
#include "status_fields.hpp"
#include <cstdio>

namespace powerwatch::management {
namespace {
using namespace detail;
void voltage(std::uint16_t v,char (&b)[8]) {
    if(v>4000) { std::snprintf(b,sizeof(b),"null"); return; }
    std::snprintf(b,sizeof(b),"%u.%u",static_cast<unsigned>(v/10),
        static_cast<unsigned>(v%10));
}
void memory(const ResourceSnapshot& r,std::uint64_t now,char (&b)[128]) {
    if(!valid_resources(r,now)) {
        std::snprintf(b,sizeof(b),"null"); return;
    }
    std::snprintf(b,sizeof(b),
        "{\"internal_free\":%lu,\"internal_min\":%lu,\"internal_largest\":%lu,\"psram_free\":%lu}",
        static_cast<unsigned long>(r.internal_free),static_cast<unsigned long>(r.internal_min),
        static_cast<unsigned long>(r.internal_largest),static_cast<unsigned long>(r.psram_free));
}
}
std::size_t status_json(const DeviceStatus& s,char* out,std::size_t cap) {
    if(!out || !cap) return 0;
    out[0]=0;
    char v[3][8]{},r[128]{},end[24]{};
    for(unsigned i=0;i<3;++i) voltage(s.network?s.voltage[i]:no_voltage,v[i]);
    memory(s.resources,s.uptime_ms,r);
    const auto fs=detail::forecast_slot(s);
    if(detail::valid_interval_end(s))
        std::snprintf(end,sizeof(end),"%lld",static_cast<long long>(s.forecast_interval_end));
    else std::snprintf(end,sizeof(end),"null");
    const auto n=std::snprintf(out,cap,
        "{\"schema\":1,\"uptime_ms\":%llu,\"network_ready\":%s,"
        "\"measurement\":{\"state\":\"%s\",\"voltage_v\":[%s,%s,%s]},"
        "\"services\":{\"telegram\":\"%s\",\"healthchecks\":\"%s\"},"
        "\"resources\":%s,\"forecast\":{\"mode\":\"%s\",\"slot\":\"%s\",\"interval_end_utc\":%s}}",
        static_cast<unsigned long long>(s.uptime_ms),s.network?"true":"false",
        supply(s.network?s.supply:Supply::unknown),v[0],v[1],v[2],
        service(s.telegram),service(s.healthchecks),r,mode(s.forecast_mode),slot(fs),end);
    if(n<0 || static_cast<std::size_t>(n)>=cap) { out[0]=0; return 0; }
    return static_cast<std::size_t>(n);
}
}
