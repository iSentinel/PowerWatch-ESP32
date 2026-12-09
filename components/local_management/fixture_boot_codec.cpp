#include "fixture_boot_codec.hpp"
#include <algorithm>

namespace powerwatch::management {
namespace {
template<class A> bool nonzero(const A& value) {
    return std::any_of(value.begin(),value.end(),[](auto byte){return byte!=0;});
}
bool valid(const FixtureBootRecord& record) {
    return record.trust.generation && nonzero(record.trust.board) &&
        nonzero(record.trust.owner_key) &&
        (record.sequence!=0)==nonzero(record.entropy);
}
std::uint32_t crc(const unsigned char* data) {
    std::uint32_t c=0xffffffffU;
    for (std::size_t i=0;i<80;++i) {
        c^=data[i];
        for (unsigned bit=0;bit<8;++bit)
            c=(c>>1)^(0xedb88320U&(0U-(c&1U)));
    }
    return ~c;
}
void put(FixtureBootBytes& bytes,std::size_t offset,unsigned size,std::uint64_t value) {
    for (unsigned i=0;i<size;++i)
        bytes[offset+i]=static_cast<unsigned char>(value>>(8*i));
}
std::uint64_t get(const unsigned char* bytes,std::size_t offset,unsigned size) {
    std::uint64_t value=0;
    for (unsigned i=0;i<size;++i) value|=std::uint64_t{bytes[offset+i]}<<(8*i);
    return value;
}
}
bool encode_fixture_boot(const FixtureBootRecord& record,FixtureBootBytes& out) {
    out={};
    if (!valid(record)) return false;
    out[0]='P'; out[1]='W'; out[2]='T'; out[3]='B'; out[4]=1;
    std::copy(record.trust.board.begin(),record.trust.board.end(),out.begin()+8);
    std::copy(record.trust.owner_key.begin(),record.trust.owner_key.end(),out.begin()+24);
    put(out,56,8,record.trust.generation);
    put(out,64,8,record.sequence);
    std::copy(record.entropy.begin(),record.entropy.end(),out.begin()+72);
    put(out,80,4,crc(out.data()));
    return true;
}
bool decode_fixture_boot(const unsigned char* data,std::size_t size,FixtureBootRecord& out) {
    out={};
    if (!data || size!=FixtureBootBytes{}.size() || data[0]!='P' ||
        data[1]!='W' || data[2]!='T' || data[3]!='B' || data[4]!=1 ||
        data[5] || data[6] || data[7] || get(data,80,4)!=crc(data)) return false;
    FixtureBootRecord record{};
    std::copy_n(data+8,16,record.trust.board.begin());
    std::copy_n(data+24,32,record.trust.owner_key.begin());
    record.trust.generation=get(data,56,8);
    record.sequence=get(data,64,8);
    std::copy_n(data+72,8,record.entropy.begin());
    if (!valid(record)) return false;
    out=record;
    return true;
}
}
