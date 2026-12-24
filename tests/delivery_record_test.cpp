#include "delivery_record.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
int main() {
    DeliveryRecord bytes{};
    DeliveryState s{}, decoded{};
    assert(!encode_delivery(s,bytes));
    assert(!decode_delivery(bytes,decoded));
    s.initialized=true; s.bot_id=1; s.chat_id=-1001234567890LL; s.boot_id=9;
    s.message_id=123; s.acknowledged=4; s.attempt=8;
    assert(encode_delivery(s,bytes));
    assert(decode_delivery(bytes,decoded));
    assert(decoded.chat_id==s.chat_id && decoded.message_id==123);
    assert(decoded.boot_id==9 && decoded.acknowledged==4 && decoded.attempt==8);
    s.pending=MessageIntent::create; s.pending_sequence=5;
    assert(encode_delivery(s,bytes) && decode_delivery(bytes,decoded));
    assert(decoded.pending==MessageIntent::create && decoded.pending_sequence==5);
    for(unsigned i=0;i<bytes.size();++i) {
        auto damaged=bytes; damaged[i]^=1;
        assert(!decode_delivery(damaged,decoded) && !decoded.initialized);
    }
    auto bad=bytes; bad[4]=3;
    delivery_put(bad,68,4,delivery_crc(bad.data(),68));
    assert(!decode_delivery(bad,decoded));
    bad=bytes; bad[7]=2;
    delivery_put(bad,68,4,delivery_crc(bad.data(),68));
    assert(!decode_delivery(bad,decoded));
    bad=bytes; delivery_put(bad,60,8,0);
    delivery_put(bad,68,4,delivery_crc(bad.data(),68));
    assert(!decode_delivery(bad,decoded));
    assert(decode_delivery(bytes,decoded) && decoded.bot_id==1);
    s.pending=MessageIntent::edit; s.message_id=0;
    assert(!encode_delivery(s,bytes));
    s.message_id=123; s.pending_sequence=3;  // below acknowledged
    assert(!encode_delivery(s,bytes));
    s.pending_sequence=7;  // a gap is fine: only the latest state is sent
    assert(encode_delivery(s,bytes));
    s.pending_sequence=4;
    assert(encode_delivery(s,bytes) && decode_delivery(bytes,decoded));
    assert(decoded.pending==MessageIntent::edit);
    s.kind=DeliveryKind::photo;
    assert(encode_delivery(s,bytes) && decode_delivery(bytes,decoded));
    assert(decoded.kind==DeliveryKind::photo);
    s.kind=static_cast<DeliveryKind>(2);
    assert(!encode_delivery(s,bytes));
    s.kind=DeliveryKind::photo;
    s.cooldown_seconds=120; s.rate_failures=2;
    assert(encode_delivery(s,bytes) && decode_delivery(bytes,decoded));
    assert(decoded.cooldown_seconds==120 && decoded.rate_failures==2);
    s.cooldown_seconds=1;
    assert(!encode_delivery(s,bytes));
    const std::uint8_t check[]={'1','2','3','4','5','6','7','8','9'};
    assert(delivery_crc(check,sizeof(check))==0xcbf43926U);
    std::puts("Telegram delivery record: PASS (72 byte corruptions, schema, pending recovery)");
}
