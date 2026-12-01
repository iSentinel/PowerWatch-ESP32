#include "espnow_voltage.hpp"

namespace powerwatch::espnow {
namespace {
constexpr std::array<std::uint8_t,8> header{'P','W','E','N',1,1,0,0};
template<class T>
void put(VoltageFrame& out,std::size_t offset,T value) {
    for(std::size_t i=0;i<sizeof(T);++i)
        out[offset+i]=static_cast<std::uint8_t>(value>>(i*8));
}
template<class T>
T get(const std::uint8_t* data,std::size_t offset) {
    std::uint64_t value=0;
    for(std::size_t i=0;i<sizeof(T);++i)
        value|=static_cast<std::uint64_t>(data[offset+i])<<(i*8);
    return static_cast<T>(value);
}
bool valid(const VoltageRecord& r) {
    if(!r.source || !r.boot || !r.sequence) return false;
    for(auto v:r.voltage)
        if(v>4000 && v!=management::no_voltage) return false;
    return true;
}
}
bool encode(const VoltageRecord& record,VoltageFrame& out) {
    out={};
    if(!valid(record)) return false;
    for(std::size_t i=0;i<header.size();++i) out[i]=header[i];
    put(out,8,record.source);
    put(out,16,record.boot);
    put(out,24,record.sequence);
    for(std::size_t i=0;i<3;++i) put(out,32+i*2,record.voltage[i]);
    return true;
}
bool decode(const std::uint8_t* data,std::size_t size,VoltageRecord& out) {
    out={};
    if(!data || size!=voltage_frame_size) return false;
    for(std::size_t i=0;i<header.size();++i)
        if(data[i]!=header[i]) return false;
    if(data[38] || data[39]) return false;
    VoltageRecord record{};
    record.source=get<std::uint64_t>(data,8);
    record.boot=get<std::uint64_t>(data,16);
    record.sequence=get<std::uint64_t>(data,24);
    for(std::size_t i=0;i<3;++i)
        record.voltage[i]=get<std::uint16_t>(data,32+i*2);
    if(!valid(record)) return false;
    out=record;
    return true;
}
bool project(std::uint64_t source,std::uint64_t boot,std::uint64_t sequence,
             const management::DeviceStatus& status,std::uint64_t now,
             VoltageFrame& out) {
    out={};
    if(!status.network || now<status.uptime_ms || now-status.uptime_ms>1000)
        return false;
    return encode({source,boot,sequence,status.voltage},out);
}
}
