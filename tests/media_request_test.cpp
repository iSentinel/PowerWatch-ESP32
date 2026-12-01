#include "media_request.hpp"
#include "bot_request.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
bool sink(void* context,const std::uint8_t*,std::size_t size) {
    *static_cast<std::size_t*>(context)+=size;
    return true;
}
}
int main() {
    VoltageSample samples[]={{2300,2300,2300},{2310,2290,2300}};
    const VoltageReport report{samples,2};
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1;
    s.attempt=1; s.pending_sequence=1; s.pending=MessageIntent::create;
    MediaRequest r{};
    BotRequest text{};
    assert(!make_media_request(s,r) && make_bot_request(s,"fixture",text));
    s.kind=DeliveryKind::photo;
    assert(!make_bot_request(s,"fixture",text));
    assert(make_media_request(s,r) && r.method=="sendPhoto");
    DeliveryRecord committed{};
    assert(encode_delivery(s,committed));
    std::size_t bytes=0;
    assert(stream_media_request(r,committed,report,sink,&bytes) && bytes==r.size);
    s.pending=MessageIntent::edit; s.message_id=42;
    assert(make_media_request(s,r) && r.method=="editMessageMedia");
    bytes=0;
    assert(!stream_media_request(r,committed,report,sink,&bytes) && !bytes);
    assert(encode_delivery(s,committed));
    assert(stream_media_request(r,committed,report,sink,&bytes) && bytes==r.size);
    bytes=0;
    auto bad=r; bad.method="sendPhoto";
    assert(!stream_media_request(bad,committed,report,sink,&bytes) && !bytes);
    bad=r; ++bad.size;
    assert(!stream_media_request(bad,committed,report,sink,&bytes) && !bytes);
    auto changed=s; ++changed.attempt;
    DeliveryRecord other{};
    assert(encode_delivery(changed,other));
    assert(!stream_media_request(r,other,report,sink,&bytes) && !bytes);
    s.pending=MessageIntent::none; s.pending_sequence=0;
    assert(!make_media_request(s,r));
    s.pending=MessageIntent::edit; s.pending_sequence=1; s.message_id=0;
    assert(!make_media_request(s,r));
    std::puts("Media request binding: PASS (kind, committed scope, method, size, attempt)");
}
