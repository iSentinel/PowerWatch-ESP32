#pragma once
#include "delivery_record.hpp"
#include "photo_multipart.hpp"

namespace powerwatch {
// Offline request preparation only. A caller must separately establish
// committed pending state, exclusive ownership and transport admission.
struct MediaRequest {
    std::string_view method{};
    std::size_t size=0;
    DeliveryRecord bound{};
};
inline bool make_media_request(const DeliveryState& pending,MediaRequest& out) {
    out={};
    if (!delivery_valid(pending) || pending.kind!=DeliveryKind::photo ||
        pending.pending==MessageIntent::none ||
        pending.message_id>static_cast<std::int64_t>(bot_id_max)) return false;
    const bool edit=pending.pending==MessageIntent::edit;
    const auto size=graphics::photo_body_size(pending.chat_id,edit?pending.message_id:0);
    if (!size || !encode_delivery(pending,out.bound)) return false;
    out.method=edit?"editMessageMedia":"sendPhoto";
    out.size=size;
    return true;
}
inline bool stream_media_request(const MediaRequest& request,
    const DeliveryRecord& committed,const graphics::VoltageReport& report,
    graphics::ByteSink sink,void* context) {
    DeliveryState pending{};
    MediaRequest expected{};
    if (request.bound!=committed || !decode_delivery(committed,pending) ||
        !make_media_request(pending,expected) || expected.method!=request.method ||
        expected.size!=request.size) return false;
    return graphics::stream_photo_body(pending.chat_id,report,sink,context,
        pending.pending==MessageIntent::edit?pending.message_id:0);
}
}
