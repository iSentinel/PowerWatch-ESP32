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

bool nonempty_string(const cJSON* value) {
    return cJSON_IsString(value) && value->valuestring && value->valuestring[0];
}

bool photo_result(const cJSON* result) {
    const auto* photos=field(result,"photo");
    if (!cJSON_IsArray(photos) || field(result,"text") ||
        field(result,"document") || field(result,"video") ||
        field(result,"animation") || field(result,"audio")) return false;
    unsigned count=0;
    for (auto* item=photos->child;item;item=item->next) {
        std::int64_t w=0,h=0,size=0;
        const auto* file_size=field(item,"file_size");
        if (++count>16 || !unique(item) ||
            !nonempty_string(field(item,"file_id")) ||
            !nonempty_string(field(item,"file_unique_id")) ||
            !integer(field(item,"width"),w) || w<=0 ||
            !integer(field(item,"height"),h) || h<=0 ||
            (file_size && (!integer(file_size,size) || size<0))) return false;
    }
    return count>0;
}

BotReply success(const cJSON* root,const DeliveryState& pending) {
    const auto* result=field(root,"result");
    if (!unique(result)||field(root,"error_code")||field(root,"description")||
        field(root,"parameters")) return {};
    if (pending.kind==DeliveryKind::photo) {
        if (!photo_result(result)) return {};
    } else if (field(result,"photo")) return {};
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
    if (status==400 && std::strstr(field(root,"description")->valuestring,
                                   "message is not modified"))
        return {RetryResult::unchanged,0,0,0};
    if (status==400||status==401||status==403||status==404)
        return {RetryResult::rejected,0,0,0};
    return {};
}
using Json=std::unique_ptr<cJSON,decltype(&cJSON_Delete)>;
Json parse_reply(std::string_view body) {
    Json root(nullptr,cJSON_Delete);
    if (!bounded(body)) return root;
    const char* end=nullptr;
    root.reset(cJSON_ParseWithLengthOpts(body.data(),body.size(),&end,false));
    if (!root||!end||!unique(root.get())) return Json(nullptr,cJSON_Delete);
    while (end<body.data()+body.size()&&
           (*end==' '||*end=='\n'||*end=='\r'||*end=='\t')) ++end;
    if (end!=body.data()+body.size()) root.reset();
    return root;
}

// The current getMe schema has no fractional/exponent-valued fields.
// Require canonical decimal integer lexemes to avoid cJSON rounding an
// almost-integer ID to the expected identity.
bool canonical_numbers(std::string_view body) {
    bool quoted=false,escaped=false;
    for (std::size_t i=0;i<body.size();++i) {
        const char c=body[i];
        if (quoted) {
            if (escaped) escaped=false;
            else if (c=='\\') escaped=true;
            else if (c=='"') quoted=false;
            continue;
        }
        if (c=='"') { quoted=true; continue; }
        if (c!='-' && (c<'0'||c>'9')) continue;
        if (c=='-') ++i;
        if (i>=body.size()||body[i]<'0'||body[i]>'9') return false;
        const auto first=i;
        while (i<body.size()&&body[i]>='0'&&body[i]<='9') ++i;
        if (i-first>16 || (i-first>1 && body[first]=='0')) return false;
        if (i<body.size() && body[i]!=' '&&body[i]!='\n'&&body[i]!='\r'&&
            body[i]!='\t'&&body[i]!=','&&body[i]!='}'&&body[i]!=']') return false;
        --i;
    }
    return true;
}

}

bool verify_bot_identity(std::string_view body,int status,
                         bool authenticated_complete,std::uint64_t expected) {
    if (!authenticated_complete||status!=200||!expected||expected>bot_id_max||
        !bounded(body)||!canonical_numbers(body)) return false;
    auto root=parse_reply(body);
    if (!root||!cJSON_IsTrue(field(root.get(),"ok"))||
        field(root.get(),"error_code")||field(root.get(),"description")||
        field(root.get(),"parameters")) return false;
    const auto* result=field(root.get(),"result");
    std::int64_t id=0;
    return unique(result)&&cJSON_IsTrue(field(result,"is_bot"))&&
        cJSON_IsString(field(result,"first_name"))&&
        integer(field(result,"id"),id)&&id>0&&
        static_cast<std::uint64_t>(id)==expected;
}

bool verify_channel_member(std::string_view body,int status,
                           bool authenticated_complete,std::uint64_t expected) {
    if (!authenticated_complete || status!=200 || !expected || expected>bot_id_max ||
        !bounded(body) || !canonical_numbers(body)) return false;
    auto root=parse_reply(body);
    if (!root || !cJSON_IsTrue(field(root.get(),"ok")) ||
        field(root.get(),"error_code") || field(root.get(),"description") ||
        field(root.get(),"parameters")) return false;
    const auto* result=field(root.get(),"result");
    if (!unique(result)) return false;
    const auto* role=field(result,"status");
    const auto* user=field(result,"user");
    std::int64_t id=0;
    return cJSON_IsString(role) && role->valuestring &&
        std::strcmp(role->valuestring,"administrator")==0 &&
        cJSON_IsTrue(field(result,"can_post_messages")) &&
        cJSON_IsTrue(field(result,"can_edit_messages")) &&
        unique(user) && cJSON_IsTrue(field(user,"is_bot")) &&
        integer(field(user,"id"),id) && id>0 &&
        static_cast<std::uint64_t>(id)==expected;
}

std::uint64_t preflight_retry_after(std::string_view body,int status,
                                    bool authenticated_complete) {
    if (!authenticated_complete || status!=429 ||
        !bounded(body) || !canonical_numbers(body)) return 0;
    auto root=parse_reply(body);
    if (!root || !cJSON_IsFalse(field(root.get(),"ok"))) return 0;
    const auto reply=failure(root.get(),status);
    return reply.outcome==RetryResult::rate_limited?reply.retry_seconds:0;
}

BotReply decode_bot_reply(std::string_view body,int status,bool authenticated_complete,
                          const DeliveryState& pending) {
    if (!authenticated_complete||!delivery_valid(pending)||
        pending.pending==MessageIntent::none||!bounded(body)||!canonical_numbers(body)) return {};
    auto root=parse_reply(body);
    if (!root) return {};
    const auto* ok=field(root.get(),"ok");
    if (status==200&&cJSON_IsTrue(ok)) return success(root.get(),pending);
    if (cJSON_IsFalse(ok)) return failure(root.get(),status);
    return {};
}

namespace {
// Fill out from one update object; false only if it has no valid ID.
bool read_update(const cJSON* update,BotUpdate& out) {
    std::int64_t id=0;
    if (!unique(update) || !integer(field(update,"update_id"),id) || id<=0) return false;
    out.update_id=id;
    const auto* message=field(update,"message");
    const auto* chat=field(message,"chat");
    const auto* from=field(message,"from");
    const auto* text=field(message,"text");
    const auto* type=field(chat,"type");
    std::int64_t chat_id=0,sender=0;
    if (!unique(message) || !unique(chat) || !unique(from) ||
        !cJSON_IsString(type) || std::strcmp(type->valuestring,"private")!=0 ||
        !integer(field(chat,"id"),chat_id) || !integer(field(from,"id"),sender) ||
        chat_id<=0 || chat_id!=sender || !nonempty_string(text)) return true;
    const auto length=std::strlen(text->valuestring);
    if (length>=out.text.size()) return true;
    std::memcpy(out.text.data(),text->valuestring,length);
    out.chat=chat_id;
    out.sender=sender;
    out.private_text=true;
    return true;
}
}

bool decode_bot_update(std::string_view body,int status,
                       bool authenticated_complete,BotUpdate& out) {
    out={};
    if (!authenticated_complete || status!=200 || !bounded(body) ||
        !canonical_numbers(body)) return false;
    auto root=parse_reply(body);
    if (!root || !cJSON_IsTrue(field(root.get(),"ok"))) return false;
    const auto* result=field(root.get(),"result");
    if (!cJSON_IsArray(result)) return false;
    const int count=cJSON_GetArraySize(result);
    if (count==0) return true;
    if (count!=1) return false;  // requested with limit=1
    return read_update(cJSON_GetArrayItem(result,0),out);
}

std::int64_t scan_update_id(std::string_view body) {
    constexpr std::string_view key="\"update_id\":";
    const auto at=body.find(key);
    if (at==body.npos) return 0;
    std::int64_t id=0;
    for (auto i=at+key.size();i<body.size() && body[i]>='0' && body[i]<='9';++i) {
        if (id>(4503599627370495LL-9)/10) return 0;
        id=id*10+(body[i]-'0');
    }
    return id;
}
}
