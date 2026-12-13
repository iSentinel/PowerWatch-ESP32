#pragma once
#include "history_record.hpp"
#include "icmp_packet.hpp"

namespace powerwatch {

// Explicit scope for one boot-local history segment. A matching header
// is a consistency check, not source authentication or send admission.
struct HistoryScope {
    IPv4 meter{};
    std::uint64_t boot_id=0;
};
using HistoryHeader=std::array<std::uint8_t,24>;

inline bool valid_history_scope(const HistoryScope& scope) {
    return private_target(scope.meter) && scope.boot_id!=0;
}

inline bool encode_history_header(const HistoryScope& scope,HistoryHeader& out) {
    out={};
    if (!valid_history_scope(scope)) return false;
    out[0]='P'; out[1]='W'; out[2]='J'; out[3]=1;
    out[4]=24; // record size
    for (unsigned i=0;i<4;++i) out[8+i]=scope.meter[i];
    for (unsigned i=0;i<8;++i)
        out[12+i]=static_cast<std::uint8_t>(scope.boot_id>>(8*i));
    const auto crc=history_crc(out);
    for (unsigned i=0;i<4;++i)
        out[20+i]=static_cast<std::uint8_t>(crc>>(8*i));
    return true;
}

inline bool decode_history_header(const HistoryHeader& in,HistoryScope& out) {
    out={};
    if (in[0]!='P'||in[1]!='W'||in[2]!='J'||in[3]!=1||
        in[4]!=24||in[5]||in[6]||in[7]) return false;
    std::uint32_t crc=0;
    for (unsigned i=0;i<4;++i) crc|=std::uint32_t(in[20+i])<<(8*i);
    if (crc!=history_crc(in)) return false;
    HistoryScope scope{};
    for (unsigned i=0;i<4;++i) scope.meter[i]=in[8+i];
    for (unsigned i=0;i<8;++i) scope.boot_id|=std::uint64_t(in[12+i])<<(8*i);
    if (!valid_history_scope(scope)) return false;
    out=scope;
    return true;
}

inline bool history_header_matches(const HistoryHeader& in,
                                   const HistoryScope& expected) {
    HistoryScope actual{};
    return valid_history_scope(expected) && decode_history_header(in,actual)
        && actual.meter==expected.meter && actual.boot_id==expected.boot_id;
}

}
