#pragma once
#include "delivery_transaction.hpp"
#include <array>
#include <cstddef>

namespace powerwatch {
using DeliveryRecord = std::array<std::uint8_t, 72>;

inline std::uint32_t delivery_crc(const std::uint8_t* p, std::size_t n) {
    std::uint32_t crc = 0xffffffffU;
    for (std::size_t i=0; i<n; ++i) {
        crc ^= p[i];
        for (unsigned j=0;j<8;++j)
            crc=(crc>>1)^(0xedb88320U & (0U-(crc&1U)));
    }
    return ~crc;
}

inline void delivery_put(DeliveryRecord& b, unsigned at, unsigned n,
                         std::uint64_t value) {
    for (unsigned i=0;i<n;++i) b[at+i]=static_cast<std::uint8_t>(value>>(8*i));
}
inline std::uint64_t delivery_get(const DeliveryRecord& b,unsigned at,unsigned n) {
    std::uint64_t value=0;
    for (unsigned i=0;i<n;++i) value|=std::uint64_t{b[at+i]}<<(8*i);
    return value;
}

inline bool encode_delivery(const DeliveryState& s, DeliveryRecord& b) {
    b.fill(0);
    if (!delivery_valid(s)) return false;
    b[0]='P'; b[1]='W'; b[2]='D'; b[3]='1'; b[4]=4;
    b[5]=s.pending==MessageIntent::create?1:s.pending==MessageIntent::edit?2:0;
    b[6]=s.rate_failures;
    b[7]=static_cast<std::uint8_t>(s.kind);
    delivery_put(b,56,4,s.cooldown_seconds);
    delivery_put(b,8,8,static_cast<std::uint64_t>(s.chat_id));
    delivery_put(b,16,8,static_cast<std::uint64_t>(s.message_id));
    delivery_put(b,24,8,s.boot_id);
    delivery_put(b,32,8,s.acknowledged);
    delivery_put(b,40,8,s.attempt);
    delivery_put(b,48,8,s.pending_sequence);
    delivery_put(b,60,8,s.bot_id);
    delivery_put(b,68,4,delivery_crc(b.data(),68));
    return true;
}

inline bool decode_delivery(const DeliveryRecord& b, DeliveryState& out) {
    out={};
    if(b[0]!='P'||b[1]!='W'||b[2]!='D'||b[3]!='1'||b[4]!=4||
       b[5]>2||b[6]>3||b[7]>1||
       delivery_get(b,68,4)!=delivery_crc(b.data(),68)) return false;
    DeliveryState s{};
    const auto chat=delivery_get(b,8,8);
    constexpr auto max=static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    s.chat_id=chat<=max?static_cast<std::int64_t>(chat):
        -1-static_cast<std::int64_t>(~chat);
    const auto message=delivery_get(b,16,8);
    if(message>max) return false;
    s.message_id=static_cast<std::int64_t>(message);
    s.boot_id=delivery_get(b,24,8);
    s.acknowledged=delivery_get(b,32,8);
    s.attempt=delivery_get(b,40,8);
    s.pending_sequence=delivery_get(b,48,8);
    s.pending=b[5]==1?MessageIntent::create:b[5]==2?MessageIntent::edit:MessageIntent::none;
    s.initialized=true;
    s.bot_id=delivery_get(b,60,8);
    s.rate_failures=b[6];
    s.kind=static_cast<DeliveryKind>(b[7]);
    s.cooldown_seconds=static_cast<std::uint32_t>(delivery_get(b,56,4));
    if(!delivery_valid(s)) return false;
    out=s;
    return true;
}
}
