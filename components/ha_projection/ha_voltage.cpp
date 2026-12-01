#include "ha_voltage.hpp"
#include <cstdio>

namespace powerwatch::ha {
namespace {
bool valid(std::string_view id,unsigned phase) {
    if(id.size()!=16 || phase>=3 || id=="0000000000000000") return false;
    for(char c:id) if(!((c>='0' && c<='9') || (c>='a' && c<='f'))) return false;
    return true;
}
template<std::size_t N,class... Args>
bool format(std::array<char,N>& out,const char* fmt,Args... args) {
    const auto n=std::snprintf(out.data(),out.size(),fmt,args...);
    return n>=0 && static_cast<std::size_t>(n)<out.size();
}
}
bool availability(std::string_view id,bool online,Message& out) {
    out={};
    if(!valid(id,0)) return false;
    if(!format(out.topic,"powerwatch/%.*s/availability",16,id.data()) ||
       !format(out.payload,"%s",online?"online":"offline")) {
        out={}; return false;
    }
    out.retain=true;
    return true;
}
bool voltage_discovery(std::string_view id,unsigned phase,Message& out) {
    out={};
    if(!valid(id,phase)) return false;
    const auto p=phase+1;
    if(!format(out.topic,"homeassistant/sensor/powerwatch_%.*s_l%u/config",16,id.data(),p) ||
       !format(out.payload,
        "{\"name\":\"L%u voltage\",\"unique_id\":\"powerwatch_%.*s_l%u\","
        "\"state_topic\":\"powerwatch/%.*s/l%u/voltage\",\"device_class\":\"voltage\","
        "\"state_class\":\"measurement\",\"unit_of_measurement\":\"V\","
        "\"availability_topic\":\"powerwatch/%.*s/availability\","
        "\"expire_after\":%u,\"device\":{\"identifiers\":[\"powerwatch_%.*s\"],\"name\":\"PowerWatch\"}}",
        p,16,id.data(),p,16,id.data(),p,16,id.data(),expire_after_s,16,id.data())) {
        out={}; return false;
    }
    out.retain=true;
    return true;
}
bool voltage_state(std::string_view id,unsigned phase,
                   const management::DeviceStatus& s,std::uint64_t now,Message& out) {
    out={};
    if(!valid(id,phase)) return false;
    if(!format(out.topic,"powerwatch/%.*s/l%u/voltage",16,id.data(),phase+1)) {
        out={}; return false;
    }
    const auto value=s.voltage[phase];
    const bool fresh=s.network && now>=s.uptime_ms && now-s.uptime_ms<=1000 && value<=4000;
    const bool ok=fresh?format(out.payload,"%u.%u",static_cast<unsigned>(value/10),
        static_cast<unsigned>(value%10)):format(out.payload,"%s","None");
    if(!ok) out={};
    return ok;
}
bool startup_message(std::string_view id,StartupItem item,
    const management::DeviceStatus& status,std::uint64_t now,Message& out) {
    out={};
    const auto i=static_cast<unsigned>(item);
    if(i>=startup_items || !valid(id,0)) return false;
    if(item==StartupItem::offline) return availability(id,false,out);
    if(item==StartupItem::online) {
        if(!status.network || now<status.uptime_ms || now-status.uptime_ms>1000)
            return false;
        return availability(id,true,out);
    }
    if(i<=3) return voltage_discovery(id,i-1,out);
    return voltage_state(id,i-4,status,now,out);
}
}
