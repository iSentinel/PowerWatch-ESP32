#include "minute_record.hpp"

namespace powerwatch::graphics {
namespace {
std::uint64_t get(const MinuteBytes& b,unsigned pos,unsigned count) {
    std::uint64_t value=0;
    for (unsigned i=0;i<count;++i) value|=std::uint64_t{b[pos+i]}<<(8*i);
    return value;
}
void put(MinuteBytes& b,unsigned pos,unsigned count,std::uint64_t value) {
    for (unsigned i=0;i<count;++i) b[pos+i]=static_cast<std::uint8_t>(value>>(8*i));
}
std::uint32_t crc(const MinuteBytes& b) {
    std::uint32_t c=0xffffffffU;
    for (unsigned i=0;i<68;++i) {
        c^=b[i];
        for (unsigned j=0;j<8;++j) c=(c>>1)^(0xedb88320U&(0U-(c&1U)));
    }
    return ~c;
}
bool valid_phase(const PhaseMinute& p,unsigned available) {
    if (!p.count) return p.minimum==missing_voltage && p.maximum==missing_voltage && !p.sum;
    if (p.count>available || p.minimum>p.maximum || p.maximum>4000) return false;
    if (p.count==1) return p.minimum==p.maximum && p.sum==p.minimum;
    // Both recorded extrema must be represented by at least one sample.
    const auto low=std::uint32_t{p.minimum}*(p.count-1)+p.maximum;
    const auto high=std::uint32_t{p.maximum}*(p.count-1)+p.minimum;
    return p.sum>=low && p.sum<=high;
}
}
bool valid_minute_record(const MinuteRecord& r) {
    const auto& m=r.minute;
    if (!private_target(r.meter) || !r.boot || m.start_ms%minute_ms ||
        !m.points || m.points>60 || m.missing>m.points) return false;
    for (const auto& phase:m.phases)
        if (!valid_phase(phase,m.points-m.missing)) return false;
    return true;
}
bool encode_minute(const MinuteRecord& r,MinuteBytes& b) {
    b={};
    if (!valid_minute_record(r)) return false;
    b[0]='P'; b[1]='W'; b[2]='M'; b[3]='H'; b[4]=1;
    for (unsigned i=0;i<4;++i) b[8+i]=r.meter[i];
    put(b,16,8,r.boot);
    put(b,24,8,r.minute.start_ms);
    put(b,32,2,r.minute.points);
    put(b,34,2,r.minute.missing);
    for (unsigned i=0;i<3;++i) {
        const auto& p=r.minute.phases[i];
        const unsigned pos=36+i*10;
        put(b,pos,2,p.minimum); put(b,pos+2,2,p.maximum);
        put(b,pos+4,4,p.sum); put(b,pos+8,2,p.count);
    }
    put(b,68,4,crc(b));
    return true;
}
bool decode_minute(const MinuteBytes& b,MinuteRecord& out) {
    out={};
    if (b[0]!='P' || b[1]!='W' || b[2]!='M' || b[3]!='H' || b[4]!=1 ||
        get(b,5,3) || get(b,12,4) || get(b,66,2) || get(b,68,4)!=crc(b)) return false;
    MinuteRecord r{};
    for (unsigned i=0;i<4;++i) r.meter[i]=b[8+i];
    r.boot=get(b,16,8);
    r.minute.start_ms=get(b,24,8);
    r.minute.points=static_cast<std::uint16_t>(get(b,32,2));
    r.minute.missing=static_cast<std::uint16_t>(get(b,34,2));
    for (unsigned i=0;i<3;++i) {
        auto& p=r.minute.phases[i];
        const unsigned pos=36+i*10;
        p.minimum=static_cast<std::uint16_t>(get(b,pos,2));
        p.maximum=static_cast<std::uint16_t>(get(b,pos+2,2));
        p.sum=static_cast<std::uint32_t>(get(b,pos+4,4));
        p.count=static_cast<std::uint16_t>(get(b,pos+8,2));
    }
    if (!valid_minute_record(r)) return false;
    out=r;
    return true;
}
}
