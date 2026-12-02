#include "telegram_runtime.hpp"
#include "telegram_profile_fixture.hpp"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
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
std::array<Reply,5> script{};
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
    count=calls=writes=commits=0; offset=0; clock_us=0;
    gate=true; fail_commit=fail_cleanup=false;
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1;
    s.cooldown_seconds=cooldown;
    if(pending) { s.pending=MessageIntent::create; s.pending_sequence=1; s.attempt=1; }
    assert(encode_delivery(s,disk));
}
BoundMeasurement sample() {
    const auto now=static_cast<std::uint64_t>(clock_us/1000);
    BoundMeasurement m{ip,{}};
    m.snapshot.observation={{{{230,true},{230,true},{230,true}}},now,true};
    m.snapshot.published_ms=now; m.snapshot.state=MainsState::present;
    m.snapshot.last_event={{SupplyChange::baseline,MainsState::unknown,
                            MainsState::present,now,false},1};
    return m;
}
ChainResult tick(TelegramRuntime& runtime) {
    return runtime.step(sample(),live,nullptr,cancel);
}
void setup_script(Reply third={"sendMessage",accepted}) {
    script={Reply{"getMe",me},Reply{"getChatMember",member},third,Reply{}};
    count=3;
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
    if(method=="getMe") assert(body=="{}" && state().pending==MessageIntent::none);
    else if(method=="getChatMember") {
        assert(body=="{\"chat_id\":-123,\"user_id\":1}");
        assert(state().pending==MessageIntent::none);
    } else if(method=="editMessageText") {
        assert(state().pending==MessageIntent::edit && state().message_id==10);
        assert(commits==3 && body.find("L1: 231.0")!=body.npos);
        assert(body.find("\"message_id\":10")!=body.npos);
    } else {
        assert(method=="sendMessage" && state().pending==MessageIntent::create);
        assert(commits==(calls==4?6U:1U) && body.find("L1: 230.0")!=body.npos);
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
// No history, report renderer, SD adapter or filesystem participates.
void cardless_cycle(const TelegramProfile& profile) {
    reset();
    script={Reply{"getMe",me},Reply{"getChatMember",member},
        Reply{"sendMessage",accepted},Reply{"editMessageText",accepted},
        Reply{"sendMessage",R"({"ok":true,"result":{"message_id":11,"chat":{"id":-123}}})"}};
    count=5;
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    assert(tick(runtime)==ChainResult::idle && calls==2);
    assert(runtime.step({},live,nullptr,cancel)==ChainResult::idle && calls==2);
    assert(tick(runtime)==ChainResult::delivered && calls==3 && commits==2);
    clock_us=60000000;
    assert(tick(runtime)==ChainResult::idle && calls==3);
    auto changed=sample();
    changed.snapshot.observation.phases[0].volts=231;
    assert(runtime.step(changed,live,nullptr,cancel)==ChainResult::delivered);
    assert(calls==4 && commits==4 && state().message_id==10);
    clock_us=61000000;
    auto absent=sample();
    absent.snapshot.observation.phases={{{0,true},{0,true},{0,true}}};
    absent.snapshot.state=MainsState::absent;
    absent.snapshot.last_event={{SupplyChange::transition,MainsState::present,
                                  MainsState::absent,61000,false},2};
    assert(runtime.step(absent,live,nullptr,cancel)==ChainResult::acknowledged);
    assert(calls==4 && commits==5);
    clock_us=120000000;
    auto restored=sample();
    restored.snapshot.last_event={{SupplyChange::transition,MainsState::absent,
                                    MainsState::present,120000,false},3};
    assert(runtime.step(restored,live,nullptr,cancel)==ChainResult::delivered);
    assert(calls==5 && commits==7 && state().message_id==11);
    assert(state().pending==MessageIntent::none);
    assert(runtime.step(restored,live,nullptr,cancel)==ChainResult::idle && calls==5);
}
void startup_faults(const TelegramProfile& profile) {
    for(unsigned fault=0;fault<4;++fault) {
        reset(0,fault==0); setup_script();
        if(fault==2) script[0]={"getMe",limited,429};
        if(fault==3) script[1]={"getChatMember",me};
        TelegramRuntime runtime(true);
        const bool ok=runtime.prepare_profile(profile,fault==1?2:1,true,0);
        assert(ok==(fault>=2));
        if(!ok) assert(!calls && !writes);
        else {
            assert(tick(runtime)==ChainResult::locked);
            assert(calls==(fault==2?1:2));
            assert(tick(runtime)==ChainResult::locked);
            if(fault==2) assert(state().cooldown_seconds==120 && state().rate_failures==1 && commits==1);
            else assert(!writes);
        }
    }
}
void delivery_faults(const TelegramProfile& profile) {
    for(unsigned fault=0;fault<3;++fault) {
        reset(); setup_script({"sendMessage",accepted,200,false});
        TelegramRuntime runtime(true);
        assert(runtime.prepare_profile(profile,1,true,0));
        assert(tick(runtime)==ChainResult::idle && calls==2);
        fail_commit=fault==0; fail_cleanup=fault==2;
        assert(tick(runtime)==ChainResult::locked && calls==(fault==0?2:3));
        assert(tick(runtime)==ChainResult::locked);
        assert(runtime.transport_cleanup_ok()==(fault!=2));
        if(fault) assert(state().pending==MessageIntent::create);
    }
}
int main() {
    TelegramProfile p;
    assert(decode_telegram_profile(telegram_fixture,p));
    normal(p); startup_faults(p); delivery_faults(p); cardless_cycle(p);
    std::puts("Cardless current-voltage cycle: PASS (create, edit, outage, restore, dedup)");
    std::puts("Telegram runtime end-to-end mock: PASS (cooldown, ordered preflight, committed POST, failures)");
}
