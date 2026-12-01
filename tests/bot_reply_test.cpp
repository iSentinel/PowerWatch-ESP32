#include "bot_reply.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;
int main() {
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
    s.message_id=9; s.pending=MessageIntent::edit;
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::uncertain);
    s.message_id=10;
    assert(decode_bot_reply(good,200,true,s).outcome==RetryResult::accepted);
    std::puts("Bot API response decoder: PASS (24 assertions)");
}
