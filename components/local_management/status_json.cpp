#include "status_json.hpp"
#include <cstdio>

namespace powerwatch::management {
namespace {
const char* supply(Supply s) {
    switch(s) {
    case Supply::pending:return "pending";
    case Supply::present:return "present";
    case Supply::partial:return "partial";
    case Supply::absent:return "absent";
    default:return "unknown";
    }
}
const char* service(Service s) {
    switch(s) {
    case Service::disabled:return "disabled";
    case Service::waiting:return "waiting";
    case Service::running:return "running";
    case Service::locked:return "locked";
    case Service::stopped:return "stopped";
    default:return "unknown";
    }
}
const char* mode(schedule::Mode m) {
    switch(m) {
    case schedule::Mode::scheduled:return "scheduled";
    case schedule::Mode::emergency:return "emergency";
    default:return "unknown";
    }
}
const char* slot(schedule::Slot s) {
    switch(s) {
    case schedule::Slot::scheduled_on:return "planned_on";
    case schedule::Slot::scheduled_off:return "planned_off";
    case schedule::Slot::possible_off:return "possible_off";
    default:return "unknown";
    }
}
void voltage(std::uint16_t v,char (&b)[8]) {
    if(v>4000) { std::snprintf(b,sizeof(b),"null"); return; }
    std::snprintf(b,sizeof(b),"%u.%u",static_cast<unsigned>(v/10),
        static_cast<unsigned>(v%10));
}
void memory(const ResourceSnapshot& r,char (&b)[128]) {
    if(!r.available || r.internal_min>r.internal_free ||
       r.internal_largest>r.internal_free) {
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
    memory(s.resources,r);
    const auto fs=s.forecast_mode==schedule::Mode::scheduled?
        s.forecast_slot:schedule::Slot::unknown;
    if(fs!=schedule::Slot::unknown && s.forecast_interval_end>0 &&
       s.forecast_interval_end<2145916800)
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
