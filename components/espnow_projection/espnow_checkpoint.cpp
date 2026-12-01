#include "espnow_checkpoint.hpp"

namespace powerwatch::espnow {
namespace {
constexpr std::array<std::uint8_t,8> header{'P','W','E','C',1,0,0,0};
std::uint32_t crc(const CheckpointRecord& b) {
    std::uint32_t c=0xffffffffU;
    for(unsigned i=0;i<40;++i) {
        c^=b[i];
        for(unsigned j=0;j<8;++j)
            c=(c>>1)^(0xedb88320U&(0U-(c&1U)));
    }
    return ~c;
}
void put(CheckpointRecord& b,unsigned offset,unsigned count,std::uint64_t n) {
    for(unsigned i=0;i<count;++i) b[offset+i]=static_cast<std::uint8_t>(n>>(8*i));
}
std::uint64_t get(const CheckpointRecord& b,unsigned offset,unsigned count) {
    std::uint64_t n=0;
    for(unsigned i=0;i<count;++i) n|=std::uint64_t{b[offset+i]}<<(8*i);
    return n;
}
bool valid(SessionCheckpoint v) {
    return v.scope.source && v.scope.peer && v.scope.revision;
}
}
bool encode_checkpoint(SessionCheckpoint v,CheckpointRecord& out) {
    out={};
    if(!valid(v)) return false;
    for(unsigned i=0;i<header.size();++i) out[i]=header[i];
    put(out,8,8,v.scope.source);
    put(out,16,8,v.scope.peer);
    put(out,24,8,v.scope.revision);
    put(out,32,8,v.epoch);
    put(out,40,4,crc(out));
    return true;
}
bool decode_checkpoint(const CheckpointRecord& b,SessionCheckpoint& out) {
    out={};
    for(unsigned i=0;i<header.size();++i) if(b[i]!=header[i]) return false;
    if(get(b,40,4)!=crc(b)) return false;
    const SessionCheckpoint value{{get(b,8,8),get(b,16,8),get(b,24,8)},get(b,32,8)};
    if(!valid(value)) return false;
    out=value;
    return true;
}
}
