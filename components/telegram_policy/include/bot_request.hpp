#pragma once
#include "delivery_transaction.hpp"
#include <array>
#include <cstdio>
#include <string_view>

namespace powerwatch {
struct BotRequest {
    std::string_view method{};
    std::array<char,2048> json{};
    std::size_t size=0;
};

inline bool append_bot_text(BotRequest& out,std::string_view text) {
    // Accept valid UTF-8 scalar values, reject control characters except LF/TAB.
    for (std::size_t i=0;i<text.size();) {
        const auto c=static_cast<unsigned char>(text[i]);
        unsigned count=1;
        std::uint32_t cp=c;
        if (c>=0xc2 && c<=0xdf) { count=2; cp=c&31; }
        else if (c>=0xe0 && c<=0xef) { count=3; cp=c&15; }
        else if (c>=0xf0 && c<=0xf4) { count=4; cp=c&7; }
        else if (c>=128) return false;
        if (count>text.size()-i) return false;
        for (unsigned k=1;k<count;++k) {
            const auto next=static_cast<unsigned char>(text[i+k]);
            if ((next&0xc0)!=0x80) return false;
            cp=(cp<<6)|(next&63);
        }
        if ((count==3 && cp<0x800)||(count==4 && cp<0x10000)||
            (cp>=0xd800 && cp<=0xdfff)||cp>0x10ffff ||
            (cp<32 && cp!=10 && cp!=9) || cp==127) return false;
        if (out.size+count+4>=out.json.size()) return false;
        if (c=='"'||c==92||c==10||c==9) {
            out.json[out.size++]=92;
            out.json[out.size++]=c==10?'n':c==9?'t':static_cast<char>(c);
        } else {
            for (unsigned k=0;k<count;++k) out.json[out.size++]=text[i+k];
        }
        i+=count;
    }
    return true;
}

// Plain text for a private chat (positive ID) or a channel (negative ID).
// silent: it arrives without a sound.
inline bool make_text_message(std::int64_t chat,std::string_view text,BotRequest& out,
                              bool silent=false) {
    out={};
    constexpr std::int64_t max_id=4503599627370495LL;
    if (!chat || chat < -max_id || chat>max_id || text.empty() || text.size()>1024) return false;
    const int n=std::snprintf(out.json.data(),out.json.size(),
        "{\"chat_id\":%lld,%s\"text\":\"",static_cast<long long>(chat),
        silent?"\"disable_notification\":true,":"");
    if (n<=0 || static_cast<std::size_t>(n)>=out.json.size()) { out={}; return false; }
    out.size=static_cast<std::size_t>(n);
    if (!append_bot_text(out,text) || out.size+3>out.json.size()) { out={}; return false; }
    out.json[out.size++]='"';
    out.json[out.size++]='}';
    out.json[out.size]=0;
    out.method="sendMessage";
    return true;
}

// silent: a new message arrives without a sound. Edits never make one.
inline bool make_bot_request(const DeliveryState& pending,std::string_view text,
                             BotRequest& out,bool silent=false) {
    out={};
    constexpr std::int64_t max_id=4503599627370495LL;
    if (!delivery_valid(pending)||pending.kind!=DeliveryKind::text||
        pending.pending==MessageIntent::none||
        pending.chat_id < -max_id || pending.chat_id>max_id ||
        pending.message_id>max_id || text.empty() || text.size()>1024) return false;
    if (pending.pending!=MessageIntent::edit)
        return make_text_message(pending.chat_id,text,out,silent);
    const int n=std::snprintf(out.json.data(),out.json.size(),
        "{\"chat_id\":%lld,\"message_id\":%lld,\"text\":\"",
        static_cast<long long>(pending.chat_id),static_cast<long long>(pending.message_id));
    if (n<0 || static_cast<std::size_t>(n)>=out.json.size()) { out={}; return false; }
    out.size=static_cast<std::size_t>(n);
    if (!append_bot_text(out,text)) { out={}; return false; }
    out.json[out.size++]='"';
    out.json[out.size++]='}';
    out.json[out.size]=0;
    out.method="editMessageText";
    return true;
}
// Ask for at most one new message. offset -1 returns only the newest
// update, which is how polling skips old messages after a boot.
inline bool make_get_updates(std::int64_t offset,unsigned timeout_s,BotRequest& out) {
    out={};
    if (offset<-1 || offset>4503599627370495LL || timeout_s>8) return false;
    const int n=std::snprintf(out.json.data(),out.json.size(),
        "{\"offset\":%lld,\"timeout\":%u,\"limit\":1,\"allowed_updates\":[\"message\"]}",
        static_cast<long long>(offset),timeout_s);
    if (n<=0 || static_cast<std::size_t>(n)>=out.json.size()) { out={}; return false; }
    out.method="getUpdates"; out.size=static_cast<std::size_t>(n);
    return true;
}

// Reply in a private chat. A channel is refused.
inline bool make_private_reply(std::int64_t chat,std::string_view text,BotRequest& out) {
    out={};
    return chat>0 && make_text_message(chat,text,out);
}

// Fixed read-only methods, no arbitrary chat or method string.
inline BotRequest make_get_me() {
    BotRequest r{};
    r.method="getMe"; r.json[0]='{'; r.json[1]='}'; r.size=2;
    return r;
}
inline bool make_get_member(std::int64_t chat,std::uint64_t bot,BotRequest& out) {
    out={};
    if (chat>=0 || chat < -static_cast<std::int64_t>(bot_id_max) ||
        !bot || bot>bot_id_max) return false;
    const int n=std::snprintf(out.json.data(),out.json.size(),
        "{\"chat_id\":%lld,\"user_id\":%llu}",
        static_cast<long long>(chat),static_cast<unsigned long long>(bot));
    if (n<=0 || static_cast<std::size_t>(n)>=out.json.size()) { out={}; return false; }
    out.method="getChatMember"; out.size=static_cast<std::size_t>(n);
    return true;
}

}
