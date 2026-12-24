#include "bot_reply.hpp"
#include "bot_preflight.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;
void identity() {
    constexpr auto good=R"({"ok":true,"result":{"id":123,"is_bot":true,"first_name":"Fixture 1.2","supports_inline_queries":false}})";
    assert(verify_bot_identity(good,200,true,123));
    assert(!verify_bot_identity(good,200,false,123));
    assert(!verify_bot_identity(good,401,true,123));
    assert(!verify_bot_identity(good,200,true,124));
    assert(!verify_bot_identity(good,200,true,0));
    assert(!verify_bot_identity(std::string(good)+" x",200,true,123));
    for(auto bad : {
        R"({"ok":true,"result":{"id":123,"is_bot":false,"first_name":"Fixture"}})",
        R"({"ok":true,"result":{"id":"123","is_bot":true,"first_name":"Fixture"}})",
        R"({"ok":true,"result":{"id":123.000000000000000001,"is_bot":true,"first_name":"Fixture"}})",
        R"({"ok":true,"result":{"id":0123,"is_bot":true,"first_name":"Fixture"}})",
        R"({"ok":true,"result":{"id":123e0,"is_bot":true,"first_name":"Fixture"}})",
        R"({"ok":true,"result":{"id":123,"id":124,"is_bot":true,"first_name":"Fixture"}})",
        R"({"ok":true,"result":{"id":123,"is_bot":true,"is_bot":false,"first_name":"Fixture"}})",
        R"({"ok":true,"result":{"id":123,"is_bot":true}})",
        R"({"ok":true,"error_code":401,"result":{"id":123,"is_bot":true,"first_name":"Fixture"}})",
        R"({"ok":false,"result":{"id":123,"is_bot":true,"first_name":"Fixture"}})"
    }) assert(!verify_bot_identity(bad,200,true,123));
    assert(verify_bot_identity(
        R"({"ok":true,"result":{"id":4503599627370495,"is_bot":true,"first_name":"Fixture"}})",
        200,true,bot_id_max));
    std::puts("Telegram getMe identity: PASS (17 assertions, no network)");
}
void member() {
    constexpr auto good=R"({"ok":true,"result":{"status":"administrator","user":{"id":123,"is_bot":true},"can_post_messages":true,"can_edit_messages":true}})";
    assert(verify_channel_member(good,200,true,123));
    assert(!verify_channel_member(good,200,false,123));
    assert(!verify_channel_member(good,403,true,123));
    assert(!verify_channel_member(good,200,true,124));
    for (auto bad : {
        R"({"ok":true,"result":{"status":"member","user":{"id":123,"is_bot":true},"can_post_messages":true,"can_edit_messages":true}})",
        R"({"ok":true,"result":{"status":"administrator","user":{"id":123,"is_bot":true},"can_post_messages":false,"can_edit_messages":true}})",
        R"({"ok":true,"result":{"status":"administrator","user":{"id":123,"is_bot":true},"can_post_messages":true}})",
        R"({"ok":true,"result":{"status":"administrator","user":{"id":123,"is_bot":false},"can_post_messages":true,"can_edit_messages":true}})",
        R"({"ok":true,"result":{"status":"administrator","user":{"id":123.0000000000000001,"is_bot":true},"can_post_messages":true,"can_edit_messages":true}})",
        R"({"ok":true,"result":{"status":"administrator","user":{"id":123,"is_bot":true},"can_post_messages":true,"can_edit_messages":true,"can_edit_messages":false}})"
    }) assert(!verify_channel_member(bad,200,true,123));
    std::puts("Telegram channel member: PASS (10 assertions)");
}
struct PreflightResponse {
    std::string_view body;
    int status;
    bool authenticated_complete;
};
void preflight() {
    constexpr auto me=R"({"ok":true,"result":{"id":123,"is_bot":true,"first_name":"Fixture"}})";
    constexpr auto member=R"({"ok":true,"result":{"status":"administrator","user":{"id":123,"is_bot":true},"can_post_messages":true,"can_edit_messages":true}})";
    for (unsigned fault=0;fault<5;++fault) {
        unsigned calls=0;
        auto exchange=[&](const BotRequest& request,auto verify) {
            ++calls;
            if (calls==1) {
                assert(request.method=="getMe");
                return verify(PreflightResponse{me,200,fault!=1});
            }
            assert(calls==2 && request.method=="getChatMember");
            assert(std::string_view(request.json.data(),request.size)==
                   "{\"chat_id\":-123,\"user_id\":123}");
            return verify(PreflightResponse{fault==3?me:member,
                                            fault==4?429:200,fault!=2});
        };
        assert(bot_preflight(exchange,-123,123)==(fault==0));
        assert(calls==(fault==1?1:2));
        calls=0;
        assert(!bot_preflight(exchange,123,123) && !calls);
    }
    std::puts("Telegram preflight: PASS (ordered identity/rights, exact request, failure short circuit)");
}
void startup_rate_limit() {
    constexpr auto rate=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
    assert(preflight_retry_after(rate,429,true)==120);
    assert(!preflight_retry_after(rate,429,false));
    assert(!preflight_retry_after(rate,200,true));
    assert(!preflight_retry_after(
        R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120.000000000000001}})",429,true));
    assert(!preflight_retry_after(
        R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":0}})",429,true));
    std::puts("Telegram preflight 429 decoder: PASS (5 assertions)");
}
void photo_reply() {
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1;
    s.attempt=1; s.pending_sequence=1; s.pending=MessageIntent::create;
    s.kind=DeliveryKind::photo;
    constexpr auto good=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123},"photo":[{"file_id":"fixture","file_unique_id":"unique","width":720,"height":480,"file_size":181551}]}})";
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::accepted);
    assert(decode_bot_reply(good,200,false,s).outcome==RetryResult::uncertain);
    for(auto bad : {
        R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})",
        R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123},"photo":[]}})",
        R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123},"photo":[{}]}})",
        R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123},"photo":[{"file_id":"fixture","file_unique_id":"unique","width":0,"height":480}]}})",
        R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123},"photo":[{"file_id":"fixture","file_unique_id":"unique","width":720,"height":480,"height":1}]}})",
        R"({"ok":true,"result":{"message_id":10.00000000000000001,"chat":{"id":-123},"photo":[{"file_id":"fixture","file_unique_id":"unique","width":720,"height":480}]}})",
        R"({"ok":true,"description":"contradiction","result":{"message_id":10,"chat":{"id":-123},"photo":[{"file_id":"fixture","file_unique_id":"unique","width":720,"height":480}]}})",
        R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123},"text":"not photo","photo":[{"file_id":"fixture","file_unique_id":"unique","width":720,"height":480}]}})"
    }) assert(decode_bot_reply(bad,200,true,s).outcome==RetryResult::uncertain);
    s.pending=MessageIntent::edit; s.message_id=10;
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::accepted);
    s.message_id=9;
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::uncertain);
    s.kind=DeliveryKind::text; s.message_id=10;
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::uncertain);
    std::puts("Telegram photo response type: PASS (13 assertions)");
}
int main() {
    identity(); member(); preflight(); startup_rate_limit(); photo_reply();
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-1001234567890LL; s.boot_id=7;
    s.attempt=1; s.pending=MessageIntent::create; s.pending_sequence=1;
    constexpr auto good=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-1001234567890}}})";
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::accepted);
    assert(decode_bot_reply(good,200,true,s).message==10);
    assert(decode_bot_reply(good,200,false,s).outcome==RetryResult::uncertain);
    assert(decode_bot_reply(good,500,true,s).outcome==RetryResult::uncertain);
    constexpr auto rate=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
    assert(decode_bot_reply(rate,429,true,s).outcome==RetryResult::rate_limited);
    assert(decode_bot_reply(rate,429,true,s).retry_seconds==120);
    assert(decode_bot_reply(rate,200,true,s).outcome==RetryResult::uncertain);
    for(auto bad: {"", "{}", R"({"ok":true,"result":true})",
                  R"({"ok":true,"ok":false,"result":{"message_id":10,"chat":{"id":-1001234567890}}})",
                  R"({"ok":true,"result":{"message_id":10,"chat":{"id":-1}}})",
                  R"({"ok":true,"result":{"message_id":10.5,"chat":{"id":-1001234567890}}})",
                  R"({"ok":true,"result":{"message_id":10,"message_id":11,"chat":{"id":-1001234567890}}})",
                  R"({"ok":true,"result":{"message_id":0,"chat":{"id":-1001234567890}}})"})
        assert(decode_bot_reply(bad,200,true,s).outcome==RetryResult::uncertain);
    for(auto bad: {R"({"ok":false,"error_code":429,"description":"fixture"})",
                  R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":0}})",
                  R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":1.5}})",
                  R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":10,"retry_after":20}})"})
        assert(decode_bot_reply(bad,429,true,s).outcome==RetryResult::uncertain);
    assert(decode_bot_reply(std::string(good)+" x",200,true,s).outcome==RetryResult::uncertain);
    assert(decode_bot_reply(std::string(16385,' '),200,true,s).outcome==RetryResult::uncertain);
    assert(decode_bot_reply(R"({"ok":false,"error_code":403,"description":"fixture"})",403,true,s).outcome==RetryResult::rejected);
    assert(decode_bot_reply(R"({"ok":false,"error_code":400,"description":"Bad Request: message is not modified: same"})",400,true,s).outcome==RetryResult::unchanged);
    assert(decode_bot_reply(R"({"ok":false,"error_code":400,"description":"Bad Request: message to edit not found"})",400,true,s).outcome==RetryResult::rejected);
    s.message_id=9; s.pending=MessageIntent::edit;
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::uncertain);
    s.message_id=10;
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::accepted);
    std::puts("Bot API response decoder: PASS (24 assertions)");
}
