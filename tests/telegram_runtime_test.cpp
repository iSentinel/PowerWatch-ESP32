#include "telegram_runtime.hpp"
#include "channel_state.hpp"
#include "telegram_profile_fixture.hpp"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
using namespace powerwatch;

struct MockClient {};
namespace {
constexpr IPv4 ip{192,168,1,10};
constexpr std::string_view me=R"({"ok":true,"result":{"id":1,"is_bot":true,"first_name":"Fixture"}})";
constexpr std::string_view member=R"({"ok":true,"result":{"status":"administrator","user":{"id":1,"is_bot":true},"can_post_messages":true,"can_edit_messages":true}})";
constexpr std::string_view accepted=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
constexpr std::string_view limited=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
struct Reply { std::string_view method,body; int status=200; bool complete=true; };
std::array<Reply,16> script{};
std::string last_reply,replies,last_post;
std::size_t file_bytes=0;
unsigned count=0,calls=0,writes=0,commits=0;
std::size_t offset=0;
std::int64_t clock_us=0;
bool gate=true,fail_commit=false,fail_cleanup=false;
DeliveryRecord disk{}, staged{};
MockClient client;
esp_http_client_config_t config{};
const std::atomic_bool cancel{false};
bool live(void*) { return gate; }
DeliveryState state() {
    DeliveryState s{};
    assert(decode_delivery(disk,s));
    return s;
}
void reset(std::uint32_t cooldown=0,bool pending=false) {
    count=calls=writes=commits=0; offset=0; clock_us=0; replies.clear();
    gate=true; fail_commit=fail_cleanup=false;
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1;
    s.cooldown_seconds=cooldown;
    if(pending) { s.pending=MessageIntent::create; s.pending_sequence=1; s.attempt=1; }
    assert(encode_delivery(s,disk));
}
// Channel message "power is on, 230 V"; not admitted while the gate is closed.
VoltageProjection sample() {
    const auto now=static_cast<std::uint64_t>(clock_us/1000);
    MeasurementSnapshot m{};
    m.observation={{{{230,true},{230,true},{230,true}}},now,true};
    m.published_ms=now; m.state=MainsState::present;
    const ChannelStatus status{MainsState::present,MainsState::unknown,1,0,0};
    return channel_projection(status,m,now,gate);
}
ChainResult tick(TelegramRuntime& runtime) {
    return runtime.step(sample(),live,nullptr,cancel);
}
void setup_script(Reply third={"sendMessage",accepted}) {
    script={Reply{"getMe",me},Reply{"getChatMember",member},third};
    count=3;
}
// getUpdates reply with one private text message from user "from".
std::string update_reply(int id,int from,const char* text) {
    char buf[320];
    std::snprintf(buf,sizeof buf,
        R"({"ok":true,"result":[{"update_id":%d,"message":{"message_id":1,)"
        R"("from":{"id":%d,"is_bot":false,"first_name":"A"},)"
        R"("chat":{"id":%d,"type":"private"},"date":1,"text":"%s"}}]})",
        id,from,from,text);
    return buf;
}
}
esp_err_t nvs_open(const char* ns,nvs_open_mode_t,nvs_handle_t* h) {
    assert(std::strcmp(ns,"pw_telegram")==0); *h=1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t,const char* key,void* out,std::size_t* size) {
    assert(std::strcmp(key,"delivery_v1")==0 && out && *size==disk.size());
    std::memcpy(out,disk.data(),disk.size()); return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t,const char* key,const void* in,std::size_t size) {
    assert(std::strcmp(key,"delivery_v1")==0 && size==disk.size());
    ++writes; std::memcpy(staged.data(),in,size); return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) {
    ++commits;
    if(fail_commit) return ESP_FAIL;
    disk=staged; return ESP_OK;
}
void nvs_close(nvs_handle_t) {}
std::int64_t esp_timer_get_time() { return clock_us; }
esp_err_t esp_crt_bundle_attach(void*) { return ESP_OK; }
esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* cfg) {
    assert(calls<count);
    config=*cfg; offset=0;
    const auto method=script[calls].method;
    constexpr std::string_view prefix="https://api.telegram.org/bot1:fixture/";
    const std::string_view url=cfg->url;
    assert(url.substr(0,prefix.size())==prefix && url.substr(prefix.size())==method);
    assert(cfg->crt_bundle_attach && !cfg->skip_cert_common_name_check &&
           cfg->disable_auto_redirect && cfg->method==HTTP_METHOD_POST);
    return &client;
}
esp_err_t esp_http_client_set_header(esp_http_client_handle_t,const char*,const char*) { return ESP_OK; }
esp_err_t esp_http_client_open(esp_http_client_handle_t,int n) { assert(n>0); return ESP_OK; }
int esp_http_client_write(esp_http_client_handle_t,const char* data,int n) {
    const auto method=script[calls].method;
    const std::string_view body(data,n);
    if(method=="sendPhoto" || method=="sendDocument") file_bytes+=static_cast<std::size_t>(n);
    else if(body.find("Підсумок")!=body.npos) last_post=body;  // evening message
    else if(method=="getMe") assert(body=="{}" && state().pending==MessageIntent::none);
    else if(method=="getUpdates") assert(body.find("\"limit\":1")!=body.npos);
    else if(body.substr(0,11)=="{\"chat_id\":" && body[11]!='-') {
        last_reply=body;  // private answer to an admin
        replies+=body;
    }
    else if(method=="getChatMember") {
        assert(body=="{\"chat_id\":-123,\"user_id\":1}");
        assert(state().pending==MessageIntent::none);
    } else {
        assert(method=="sendMessage" && state().pending==MessageIntent::create);
        assert(commits==1 && body.find("L1: 230.0")!=body.npos);
    }
    return n;
}
std::int64_t esp_http_client_fetch_headers(esp_http_client_handle_t) {
    esp_http_client_event_t event{};
    event.event_id=HTTP_EVENT_ON_HEADER; event.user_data=config.user_data;
    char key[]="Content-Length", value[24]{};
    const auto size=script[calls].body.size();
    std::snprintf(value,sizeof(value),"%zu",size);
    event.header_key=key; event.header_value=value;
    assert(config.event_handler(&event)==ESP_OK);
    return static_cast<std::int64_t>(size);
}
int esp_http_client_get_status_code(esp_http_client_handle_t) { return script[calls].status; }
bool esp_http_client_is_chunked_response(esp_http_client_handle_t) { return false; }
int esp_http_client_read(esp_http_client_handle_t,char* data,int n) {
    const auto body=script[calls].body.substr(offset);
    const auto amount=body.size()<static_cast<std::size_t>(n)?body.size():static_cast<std::size_t>(n);
    std::memcpy(data,body.data(),amount); offset+=amount;
    return static_cast<int>(amount);
}
bool esp_http_client_is_complete_data_received(esp_http_client_handle_t) {
    return script[calls].complete;
}
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t) { ++calls; return fail_cleanup?ESP_FAIL:ESP_OK; }

void normal(const TelegramProfile& profile) {
    reset(60); setup_script();
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    assert(tick(runtime)==ChainResult::cooldown && !calls && !writes);
    clock_us=60000000;
    gate=false;
    assert(tick(runtime)==ChainResult::idle && !calls);
    gate=true;
    assert(tick(runtime)==ChainResult::idle && calls==2 && !writes);
    assert(tick(runtime)==ChainResult::delivered && calls==3 && commits==2);
    assert(state().message_id==10 && state().pending==MessageIntent::none);
    clock_us=120000000;
    assert(tick(runtime)==ChainResult::idle && calls==3 && commits==2);
}
void startup_faults(const TelegramProfile& profile) {
    for(unsigned fault=0;fault<4;++fault) {
        reset(0,fault==0); setup_script();
        if(fault==2) script[0]={"getMe",limited,429};
        if(fault==3) script[1]={"getChatMember",me};
        TelegramRuntime runtime(true);
        const bool ok=runtime.prepare_profile(profile,fault==1?2:1,true,0);
        assert(ok==(fault!=1));  // wrong boot is refused before any request
        if(!ok) { assert(!calls && !writes); continue; }
        if(fault==0) {
            // The unfinished create from before is kept for the admin.
            assert(state().pending==MessageIntent::create && !commits);
            assert(runtime.waiting_for_admin());
            continue;
        }
        // A failed startup check waits and tries again; it never locks.
        assert(tick(runtime)==ChainResult::cooldown);
        assert(calls==(fault==2?1:2));
        assert(tick(runtime)==ChainResult::cooldown && calls==(fault==2?1:2));
        if(fault==2) assert(state().cooldown_seconds==120 && state().rate_failures==1 && commits==1);
        else assert(!writes);
        // The bot is not shown as working, and the reason can be logged.
        const auto& failure=runtime.startup_failure();
        assert(!runtime.verified() && failure.count==1);
        assert(failure.method==(fault==2?"getMe":"getChatMember") && failure.status==(fault==2?429:200));
    }
}
// A wrong token: Telegram answers 401 to the first request.
void wrong_token(const TelegramProfile& profile) {
    reset(); setup_script();
    script[0]={"getMe",R"({"ok":false,"error_code":401,"description":"Unauthorized"})",401};
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0) && !runtime.startup_failure().count);
    assert(tick(runtime)==ChainResult::cooldown && calls==1 && !runtime.verified());
    assert(runtime.startup_failure().method=="getMe" && runtime.startup_failure().status==401);
}
void delivery_faults(const TelegramProfile& profile) {
    for(unsigned fault=0;fault<3;++fault) {
        reset(); setup_script({"sendMessage",accepted,200,false});
        TelegramRuntime runtime(true);
        assert(runtime.prepare_profile(profile,1,true,0));
        assert(tick(runtime)==ChainResult::idle && calls==2);
        fail_commit=fault==0; fail_cleanup=fault==2;
        if(fault==0) {
            // NVS cannot store the attempt: nothing is sent, the bot locks.
            assert(tick(runtime)==ChainResult::locked && calls==2);
            assert(tick(runtime)==ChainResult::locked);
            continue;
        }
        // No complete reply for a new message: it stays open, nothing is
        // sent again until the admin answers.
        assert(tick(runtime)==ChainResult::waiting && calls==3);
        assert(state().pending==MessageIntent::create && runtime.waiting_for_admin());
        assert(tick(runtime)==ChainResult::waiting && calls==3);
        assert(runtime.transport_cleanup_ok()==(fault!=2));
    }
}
void commands(const TelegramProfile& profile) {
    reset(); setup_script();
    const auto old=update_reply(20,5,"/status"), fresh=update_reply(21,5,"/status");
    const auto stranger=update_reply(22,6,"/status");
    script[2]={"getUpdates",old}; script[3]={"sendMessage",accepted};
    script[4]={"getUpdates",fresh}; script[5]={"sendMessage",accepted};
    script[6]={"getUpdates",stranger};
    count=7;
    TelegramAdmins admins; admins.ids[0]=5; admins.count=1;
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    const auto poll=[&] { runtime.poll_commands(sample(),live,nullptr,cancel,admins); };
    assert(tick(runtime)==ChainResult::idle && calls==2);
    poll();  // first poll: the old message is skipped, no reply
    assert(calls==3 && last_reply.empty());
    assert(tick(runtime)==ChainResult::delivered && calls==4);
    poll();  // too soon for the next poll
    assert(calls==4);
    clock_us+=3000000;
    poll();
    assert(calls==6 && last_reply.find("L1: 230.0")!=last_reply.npos);
    clock_us+=3000000; last_reply.clear();
    poll();  // not an admin: read, but no reply
    assert(calls==7 && last_reply.empty());
}
// /outages gets the text from its source.
std::string_view reports(BotCommandKind kind,std::string_view argument) {
    if (kind==BotCommandKind::limits) return argument;
    if (kind==BotCommandKind::today) return "Підсумок дня";
    return kind==BotCommandKind::outages?"Без світла":std::string_view{};
}
void outages_command(const TelegramProfile& profile) {
    reset(); setup_script();
    const auto first=update_reply(20,5,"/help"), ask=update_reply(21,5,"/outages");
    const auto again=update_reply(22,5,"/outages");
    script[2]={"getUpdates",first};
    script[3]={"getUpdates",ask}; script[4]={"sendMessage",accepted};
    script[5]={"getUpdates",again}; script[6]={"sendMessage",accepted};
    count=7;
    TelegramAdmins admins; admins.ids[0]=5; admins.count=1;
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    const auto poll=[&](const ReportSources& sources) {
        clock_us+=3000000; last_reply.clear();
        runtime.poll_commands(sample(),live,nullptr,cancel,admins,sources);
    };
    assert(tick(runtime)==ChainResult::idle && calls==2);
    poll({reports});
    poll({reports});
    assert(calls==5 && last_reply.find("Без світла")!=last_reply.npos);
    poll({});  // no source of reports
    assert(calls==7 && last_reply.find("ще немає")!=last_reply.npos);
    // A setting gets the word after the command.
    const auto change=update_reply(23,5,"/limits 198-242");
    script[7]={"getUpdates",change}; script[8]={"sendMessage",accepted}; count=9;
    poll({reports});
    assert(calls==9 && last_reply.find("\"198-242\"")!=last_reply.npos);
}
// The evening message goes to the channel once and leaves the message about
// the power state alone. /today answers with the same text in private.
void day_report(const TelegramProfile& profile) {
    reset(); setup_script();
    const auto first=update_reply(20,5,"/help"), ask=update_reply(21,5,"/today");
    const auto again=update_reply(22,5,"/schedule");
    script[3]={"sendMessage",accepted}; script[4]={"sendMessage",limited,429};
    script[5]={"getUpdates",first};
    script[6]={"getUpdates",ask}; script[7]={"sendMessage",accepted};
    script[8]={"getUpdates",again}; script[9]={"sendMessage",accepted};
    count=10;
    TelegramAdmins admins; admins.ids[0]=5; admins.count=1;
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    const auto post=[&] { return runtime.post_once(reports(BotCommandKind::today,{}),true,live,nullptr,cancel); };
    assert(!runtime.can_post() && !post() && !calls);  // before the startup check
    assert(tick(runtime)==ChainResult::idle && runtime.verified() && !runtime.startup_failure().count);
    assert(tick(runtime)==ChainResult::delivered && calls==3);
    const auto before=disk;
    last_post.clear();
    assert(post() && calls==4);
    assert(last_post=="{\"chat_id\":-123,\"disable_notification\":true,\"text\":\"Підсумок дня\"}");
    assert(!post() && calls==5 && disk==before && runtime.can_post());  // refused by Telegram
    const auto poll=[&](const ReportSources& sources) {
        clock_us+=3000000; last_reply.clear(); last_post.clear();
        runtime.poll_commands(sample(),live,nullptr,cancel,admins,sources);
    };
    poll({reports});
    poll({reports});
    assert(calls==8 && last_post=="{\"chat_id\":5,\"text\":\"Підсумок дня\"}");
    poll({reports});  // /schedule without a schedule
    assert(calls==10 && last_reply.find("ще немає")!=last_reply.npos);
}
// /chart and /export send the whole file, or a short text while there is no data.
const graphics::VoltageReport* no_chart() { return nullptr; }
const graphics::VoltageReport* chart() {
    static const graphics::VoltageSample samples[]={{2300,2300,2300},{2310,2310,2310}};
    static const graphics::VoltageReport report=[] {
        graphics::VoltageReport r{samples,2};
        r.start_minute=0; r.point_minutes=12;
        return r;
    }();
    return &report;
}
VoltageCsv no_table() { return {}; }
VoltageCsv table() { return {chart(),1798106400}; }
void file_command(const TelegramProfile& profile,const char* command,const char* method,
                  std::size_t size) {
    reset(); setup_script();
    const auto first=update_reply(20,5,"/help"), ask=update_reply(21,5,command);
    const auto again=update_reply(22,5,command);
    script[2]={"getUpdates",first};
    script[3]={"getUpdates",ask}; script[4]={method,accepted};
    script[5]={"getUpdates",again}; script[6]={"sendMessage",accepted};
    count=7;
    TelegramAdmins admins; admins.ids[0]=5; admins.count=1;
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    const auto poll=[&](const ReportSources& sources) {
        clock_us+=3000000; last_reply.clear(); file_bytes=0;
        runtime.poll_commands(sample(),live,nullptr,cancel,admins,sources);
    };
    assert(tick(runtime)==ChainResult::idle && calls==2);
    poll({});
    poll({nullptr,chart,table});
    assert(calls==5 && file_bytes==size && last_reply.empty());
    poll({nullptr,no_chart,no_table});
    assert(calls==7 && !file_bytes && last_reply.find("ще немає")!=last_reply.npos);
}
void file_commands(const TelegramProfile& profile) {
    const CsvMessage message{5,table()};
    BotUpload upload;
    assert(make_csv_upload(message,upload));
    file_command(profile,"/chart","sendPhoto",graphics::photo_body_size(5));
    file_command(profile,"/export","sendDocument",upload.size);
}
// A new message without a reply. Both admins are asked once in private
// with the code. An answer with an old code, a bare /sent and a late
// answer from the second admin change nothing; the message is never
// posted a second time.
void unknown_create(const TelegramProfile& profile) {
    reset(); setup_script({"sendMessage",accepted,200,false});
    TelegramAdmins admins; admins.ids[0]=5; admins.ids[1]=6; admins.count=2;
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    assert(tick(runtime)==ChainResult::idle && calls==2);
    assert(tick(runtime)==ChainResult::waiting && calls==3);
    CreateCode code{}, old{};
    auto earlier=state(); --earlier.attempt;
    assert(create_code(state(),code) && create_code(earlier,old));
    const std::string now_code(code.data()), old_code(old.data());
    const auto first=update_reply(30,5,"/status");
    const auto stale=update_reply(31,6,("/sent "+old_code).c_str());
    const auto bare=update_reply(32,6,"/sent");
    const auto sent=update_reply(33,5,("/sent "+now_code).c_str());
    const auto late=update_reply(34,6,("/resend "+now_code).c_str());
    script[3]=script[4]={"sendMessage",accepted};  // the question to both admins
    script[5]={"getUpdates",first};
    const std::string_view answers[]={stale,bare,sent,late};
    for(unsigned i=0;i<4;++i) {
        script[6+2*i]={"getUpdates",answers[i]};
        script[7+2*i]={"sendMessage",accepted};
    }
    count=14;
    const auto poll=[&] {
        clock_us+=3000000; last_reply.clear();
        runtime.poll_commands(sample(),live,nullptr,cancel,admins);
    };
    poll();
    assert(calls==6 && replies.find("/sent "+now_code)!=replies.npos);
    assert(replies.find("\"chat_id\":6,")!=replies.npos);
    for(unsigned i=0;i<2;++i) {  // old code, then no code
        poll();
        assert(last_reply.find("Код не підходить")!=last_reply.npos && runtime.waiting_for_admin());
    }
    poll();
    assert(calls==12 && last_reply.find("Добре")!=last_reply.npos);
    assert(!runtime.waiting_for_admin() && state().pending==MessageIntent::none);
    poll();  // the second admin answers /resend late: nothing is sent again
    assert(calls==14 && last_reply.find("Код не підходить")!=last_reply.npos);
    clock_us+=120000000;
    assert(tick(runtime)==ChainResult::idle && calls==14);  // no second post
}
int main() {
    TelegramProfile p;
    assert(decode_telegram_profile(telegram_fixture,p));
    normal(p); startup_faults(p); wrong_token(p); delivery_faults(p); commands(p);
    outages_command(p); file_commands(p); day_report(p); unknown_create(p);
    std::puts("Telegram runtime end-to-end mock: PASS (cooldown, ordered preflight, committed POST, retry after failures, admin commands, lost reply asks two admins, old and late answers ignored)");
}
