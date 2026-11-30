#pragma once
#include "hybrid_monitor.hpp"

namespace powerwatch {
using HybridRecord = std::array<std::uint8_t,56>;
struct HybridProfile {
    bool enabled=false, direct_mains=false, independent_reference=false;
    IPv4 meter{},reference{};
    std::array<char,36> uuid{};

    HybridConfig config() const {
        return {enabled,direct_mains,independent_reference,meter,reference,
                {uuid.data(),uuid.size()}};
    }
};

inline std::uint32_t hybrid_crc(const HybridRecord& b) {
    std::uint32_t crc=0xffffffffU;
    for (unsigned i=0;i<52;++i) {
        crc^=b[i];
        for (unsigned k=0;k<8;++k)
            crc=(crc>>1)^(0xedb88320U & (0U-(crc&1U)));
    }
    return ~crc;
}

inline bool hybrid_profile_valid(const HybridProfile& p) {
    if (!p.enabled) {
        return !p.direct_mains && !p.independent_reference &&
               p.meter==IPv4{} && p.reference==IPv4{} &&
               p.uuid==std::array<char,36>{};
    }
    return pair_valid(p.meter,p.reference) &&
           uuid_valid({p.uuid.data(),p.uuid.size()});
}

inline bool encode_hybrid(const HybridProfile& p, HybridRecord& b) {
    b.fill(0);
    if (!hybrid_profile_valid(p)) return false;
    b[0]='P'; b[1]='W'; b[2]='H'; b[3]='C'; b[4]=1;
    b[5]=(p.enabled?1:0)|(p.direct_mains?2:0)|(p.independent_reference?4:0);
    for (unsigned i=0;i<4;++i) {
        b[8+i]=p.meter[i]; b[12+i]=p.reference[i];
    }
    for (unsigned i=0;i<36;++i) b[16+i]=static_cast<std::uint8_t>(p.uuid[i]);
    const auto crc=hybrid_crc(b);
    for (unsigned i=0;i<4;++i) b[52+i]=static_cast<std::uint8_t>(crc>>(8*i));
    return true;
}

inline bool decode_hybrid(const HybridRecord& b, HybridProfile& out) {
    out={};
    if (b[0]!='P'||b[1]!='W'||b[2]!='H'||b[3]!='C'||b[4]!=1||
        (b[5]&0xf8)||b[6]||b[7]) return false;
    std::uint32_t crc=0;
    for (unsigned i=0;i<4;++i) crc|=std::uint32_t{b[52+i]}<<(8*i);
    if (crc!=hybrid_crc(b)) return false;
    HybridProfile p{};
    p.enabled=(b[5]&1)!=0;
    p.direct_mains=(b[5]&2)!=0;
    p.independent_reference=(b[5]&4)!=0;
    for (unsigned i=0;i<4;++i) {
        p.meter[i]=b[8+i]; p.reference[i]=b[12+i];
    }
    for (unsigned i=0;i<36;++i) p.uuid[i]=static_cast<char>(b[16+i]);
    if (!hybrid_profile_valid(p)) return false;
    out=p;
    return true;
}
}
