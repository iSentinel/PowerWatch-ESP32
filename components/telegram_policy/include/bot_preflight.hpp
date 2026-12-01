#pragma once
#include "bot_request.hpp"
#include "bot_reply.hpp"

namespace powerwatch {
// Exchange is synchronous, uses a fixed token, and invokes the verifier
// on the exact response before releasing its private response buffer.
template<class Exchange>
bool bot_preflight(Exchange& exchange,std::int64_t chat,std::uint64_t bot) {
    BotRequest member{};
    if (!make_get_member(chat,bot,member)) return false;
    if (!exchange(make_get_me(),[bot](const auto& r) {
        return verify_bot_identity(r.body,r.status,r.authenticated_complete,bot);
    })) return false;
    return exchange(member,[bot](const auto& r) {
        return verify_channel_member(r.body,r.status,r.authenticated_complete,bot);
    });
}
}
