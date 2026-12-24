#include "bot_request.hpp"
#include <cassert>
#include <string>
#include <cstdio>
using namespace powerwatch;

int main() {
    assert(bot_token_id("1:fixture")==1);
    assert(bot_token_id("4503599627370495:fixture")==bot_id_max);
    for(auto bad: {"0:fixture","01:fixture","4503599627370496:fixture",
                   "1:","1:bad/path","x:fixture","1:bad:fixture"})
        assert(!bot_token_id(bad));
    const auto me=make_get_me();
    assert(me.method=="getMe" && std::string_view(me.json.data(),me.size)=="{}");
    BotRequest member{};
    assert(make_get_member(-123,1,member));
    assert(member.method=="getChatMember" &&
           std::string_view(member.json.data(),member.size)=="{\"chat_id\":-123,\"user_id\":1}");
    assert(!make_get_member(123,1,member));
    assert(!make_get_member(-123,0,member));
    DeliveryState s{};
    BotRequest r{};
    assert(!make_bot_request(s,"test",r));
    s.initialized=true; s.bot_id=1; s.chat_id=-1001234567890LL; s.boot_id=1;
    s.pending=MessageIntent::create; s.pending_sequence=1; s.attempt=1;
    assert(make_bot_request(s,"Є світло\nL1: 230.0 В",r));
    assert(r.method=="sendMessage");
    assert(std::string_view(r.json.data(),r.size)==
           "{\"chat_id\":-1001234567890,\"text\":\"Є світло\\nL1: 230.0 В\"}");
    assert(make_bot_request(s,"test",r,true));
    assert(std::string_view(r.json.data(),r.size)==
           "{\"chat_id\":-1001234567890,\"disable_notification\":true,\"text\":\"test\"}");
    s.pending=MessageIntent::edit; s.message_id=7;
    assert(make_bot_request(s,"test",r,true));  // an edit never makes a sound
    assert(std::string_view(r.json.data(),r.size)==
           "{\"chat_id\":-1001234567890,\"message_id\":7,\"text\":\"test\"}");
    assert(make_bot_request(s,"quote \" slash \\ tab\t",r));
    assert(r.method=="editMessageText");
    assert(std::string_view(r.json.data(),r.size)==
           "{\"chat_id\":-1001234567890,\"message_id\":7,\"text\":\"quote \\\" slash \\\\ tab\\t\"}");
    assert(!make_bot_request(s,"",r));
    assert(!make_bot_request(s,std::string(1025,'a'),r));
    assert(make_bot_request(s,std::string(1024,'a'),r));
    assert(!make_bot_request(s,std::string(1024,'"'),r));
    for(auto bad : {"\xc0\x80","\xed\xa0\x80","\xf4\x90\x80\x80","\xe2\x82","\x01"})
        assert(!make_bot_request(s,bad,r) && r.method.empty() && r.size==0);
    assert(!make_bot_request(s,std::string_view("a\0b",3),r));
    assert(make_bot_request(s,"⚡ Напруга",r));
    s.chat_id=4503599627370496LL;
    assert(!make_bot_request(s,"test",r));
    s.chat_id=-123; s.message_id=0;
    assert(!make_bot_request(s,"test",r));
    std::puts("Telegram request encoding: PASS (create/edit, UTF-8, escaping, bounds)");
}
