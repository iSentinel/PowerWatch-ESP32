#include "bot_reply.hpp"
#include "cJSON.h"
#include <cmath>
#include <cstring>
#include <memory>

namespace powerwatch {
namespace {
bool bounded(std::string_view s) {
    if (s.empty() || s.size()>16384 || s.find('\0')!=s.npos ||
        s.find("\\u0000")!=s.npos) return false;
    unsigned depth=0;
    bool quoted=false, escaped=false;
    for (char c:s) {
        if (quoted) {
            if (escaped) escaped=false;
            else if (c=='\\') escaped=true;
            else if (c=='"') quoted=false;
            else if (static_cast<unsigned char>(c)<32) return false;
        } else if (c=='"') quoted=true;
        else if (c=='{'||c=='[') { if (++depth>16) return false; }
        else if (c=='}'||c==']') { if (!depth) return false; --depth; }
        else if (static_cast<unsigned char>(c)<32 && c!='\t' && c!='\r' && c!='\n')
            return false;
    }
    return !quoted && depth==0;
}

bool unique(const cJSON* root) {
    if (!cJSON_IsObject(root)) return false;
    unsigned count=0;
    for (auto* a=root->child;a;a=a->next) {
        if (!a->string || ++count>128) return false;
        for (auto* b=a->next;b;b=b->next)
            if (!b->string || std::strcmp(a->string,b->string)==0) return false;
    }
    return true;
}

const cJSON* field(const cJSON* root,const char* key) {
    return cJSON_GetObjectItemCaseSensitive(root,key);
}

bool integer(const cJSON* value,std::int64_t& out) {
    if (!cJSON_IsNumber(value)) return false;
    const auto n=value->valuedouble;
    constexpr double limit=4503599627370495.0;
    if (!std::isfinite(n)||n < -limit||n>limit||std::trunc(n)!=n) return false;
    out=static_cast<std::int64_t>(n);
    return true;
}

BotReply success(const cJSON* root,const DeliveryState& pending) {
    const auto* result=field(root,"result");
    if (!unique(result)||field(root,"error_code")) return {};
    const auto* chat=field(result,"chat");
    if (!unique(chat)) return {};
    std::int64_t id=0,message=0;
    if (!integer(field(chat,"id"),id)||!integer(field(result,"message_id"),message))
        return {};
    auto state=pending;
    if (!settle_delivery(state,pending.attempt,DeliveryOutcome::accepted,id,message))
        return {};
    return {RetryResult::accepted,id,message,0};
}

BotReply failure(const cJSON* root,int status) {
    std::int64_t code=0,seconds=0;
    if (field(root,"result")||!integer(field(root,"error_code"),code)||
        code!=status||!cJSON_IsString(field(root,"description"))) return {};
    if (status==429) {
        const auto* parameters=field(root,"parameters");
        if (!unique(parameters)||!integer(field(parameters,"retry_after"),seconds)||
            seconds<=0) return {};
        return {RetryResult::rate_limited,0,0,static_cast<std::uint64_t>(seconds)};
    }
    if (status==400||status==401||status==403||status==404)
        return {RetryResult::rejected,0,0,0};
    return {};
}
}

BotReply decode_bot_reply(std::string_view body,int status,bool authenticated_complete,
                          const DeliveryState& pending) {
    if (!authenticated_complete||!delivery_valid(pending)||
        pending.pending==MessageIntent::none||!bounded(body)) return {};
    const char* end=nullptr;
    std::unique_ptr<cJSON,decltype(&cJSON_Delete)> root(
        cJSON_ParseWithLengthOpts(body.data(),body.size(),&end,false),cJSON_Delete);
    if (!root||!end||!unique(root.get())) return {};
    while (end<body.data()+body.size()&&
           (*end==' '||*end=='\n'||*end=='\r'||*end=='\t')) ++end;
    if (end!=body.data()+body.size()) return {};
    const auto* ok=field(root.get(),"ok");
    if (status==200&&cJSON_IsTrue(ok)) return success(root.get(),pending);
    if (cJSON_IsFalse(ok)) return failure(root.get(),status);
    return {};
}
}
