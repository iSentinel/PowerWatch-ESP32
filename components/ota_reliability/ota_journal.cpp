#include "ota_journal.hpp"
#include <algorithm>

namespace powerwatch::ota {
namespace {
template<class A> bool zero(const A& values) {
    return std::all_of(values.begin(),values.end(),[](auto x){return x==0;});
}
bool empty(const ReleaseIdentity& v) {
    return zero(v.version) && v.slot==0 && v.sequence==0 && zero(v.sha256);
}
std::uint32_t crc(const JournalRecord& b) {
    std::uint32_t c=0xffffffffU;
    for (unsigned i=0;i<104;++i) {
        c^=b[i];
        for (unsigned j=0;j<8;++j)
            c=(c>>1)^(0xedb88320U&(0U-(c&1U)));
    }
    return ~c;
}
void put(JournalRecord& b,unsigned offset,unsigned count,std::uint64_t value) {
    for (unsigned i=0;i<count;++i) b[offset+i]=static_cast<std::uint8_t>(value>>(8*i));
}
std::uint64_t get(const JournalRecord& b,unsigned offset,unsigned count) {
    std::uint64_t value=0;
    for (unsigned i=0;i<count;++i) value|=std::uint64_t{b[offset+i]}<<(8*i);
    return value;
}
void put_identity(JournalRecord& b,unsigned pos,const ReleaseIdentity& v) {
    for (unsigned i=0;i<3;++i) put(b,pos+2*i,2,v.version[i]);
    b[pos+6]=v.slot;
    put(b,pos+8,8,v.sequence);
    std::copy(v.sha256.begin(),v.sha256.end(),b.begin()+pos+16);
}
bool get_identity(const JournalRecord& b,unsigned pos,ReleaseIdentity& v) {
    if (b[pos+7]!=0) return false;
    for (unsigned i=0;i<3;++i) v.version[i]=static_cast<std::uint16_t>(get(b,pos+2*i,2));
    v.slot=b[pos+6];
    v.sequence=get(b,pos+8,8);
    std::copy_n(b.begin()+pos+16,32,v.sha256.begin());
    return true;
}
}
bool valid_identity(const ReleaseIdentity& v) noexcept {
    return !zero(v.version) && v.slot<=1 && v.sequence!=0 && !zero(v.sha256);
}
bool valid_journal(const OtaJournal& j) noexcept {
    if (!valid_identity(j.confirmed)) return false;
    if (j.stage==JournalStage::Stable) return empty(j.candidate);
    if (j.stage!=JournalStage::Prepared && j.stage!=JournalStage::Approved) return false;
    const auto& old=j.confirmed;
    const auto& next=j.candidate;
    return valid_identity(next) && old.slot!=next.slot && old.sha256!=next.sha256 &&
        old.sequence<next.sequence && old.version<next.version;
}
bool encode_journal(const OtaJournal& j,JournalRecord& out) noexcept {
    out={};
    if (!valid_journal(j)) return false;
    out[0]='P'; out[1]='W'; out[2]='O'; out[3]='T'; out[4]=1;
    out[5]=static_cast<std::uint8_t>(j.stage);
    put_identity(out,8,j.confirmed);
    put_identity(out,56,j.candidate);
    put(out,104,4,crc(out));
    return true;
}
bool decode_journal(const JournalRecord& b,OtaJournal& out) noexcept {
    out={};
    if (b[0]!='P' || b[1]!='W' || b[2]!='O' || b[3]!='T' || b[4]!=1 ||
        b[6]!=0 || b[7]!=0 || get(b,104,4)!=crc(b)) return false;
    OtaJournal j{};
    j.stage=static_cast<JournalStage>(b[5]);
    if (!get_identity(b,8,j.confirmed) || !get_identity(b,56,j.candidate) ||
        !valid_journal(j)) return false;
    out=j;
    return true;
}
}
