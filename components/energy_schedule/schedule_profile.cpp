#include "schedule_profile.hpp"

namespace powerwatch::schedule {
namespace {
std::uint32_t crc(const ScheduleRecord& b) {
    std::uint32_t c=0xffffffffU;
    for(unsigned i=0;i<20;++i) {
        c^=b[i];
        for(unsigned k=0;k<8;++k) c=(c>>1)^(0xedb88320U&(0U-(c&1U)));
    }
    return ~c;
}
void put(ScheduleRecord& b,unsigned at,unsigned count,std::uint64_t value) {
    for(unsigned i=0;i<count;++i) b[at+i]=static_cast<std::uint8_t>(value>>(8*i));
}
std::uint64_t get(const ScheduleRecord& b,unsigned at,unsigned count) {
    std::uint64_t value=0;
    for(unsigned i=0;i<count;++i) value|=std::uint64_t{b[at+i]}<<(8*i);
    return value;
}
}
bool valid_schedule_profile(const ScheduleProfile& p) {
    if(!p.enabled) return p.scope==Scope{} && !p.refresh_seconds;
    return valid_scope(p.scope) && p.refresh_seconds>=min_refresh_seconds &&
           p.refresh_seconds<=max_refresh_seconds;
}
bool encode_schedule_profile(const ScheduleProfile& p,ScheduleRecord& b) {
    b={};
    if(!valid_schedule_profile(p)) return false;
    b[0]='P'; b[1]='W'; b[2]='E'; b[3]='S'; b[4]=1;
    b[5]=p.enabled?1:0; b[6]=static_cast<std::uint8_t>(p.scope.provider);
    put(b,8,8,p.scope.location);
    put(b,16,4,p.refresh_seconds);
    put(b,20,4,crc(b));
    return true;
}
bool decode_schedule_profile(const ScheduleRecord& b,ScheduleProfile& out) {
    out={};
    if(b[0]!='P'||b[1]!='W'||b[2]!='E'||b[3]!='S'||b[4]!=1||
        b[5]>1||b[7]||get(b,20,4)!=crc(b)) return false;
    const ScheduleProfile p{b[5]!=0,{static_cast<Provider>(b[6]),get(b,8,8)},
        static_cast<std::uint32_t>(get(b,16,4))};
    if(!valid_schedule_profile(p)) return false;
    out=p;
    return true;
}
bool schedule_admitted(const ScheduleProfile& p,ScheduleAdmission g) {
    return p.enabled && valid_schedule_profile(p) && g.opt_in &&
        g.contract_qualified && g.scope_resolved && g.trusted_time &&
        g.transport_qualified;
}
}
