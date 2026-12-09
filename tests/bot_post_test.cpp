#include "bot_post_driver.hpp"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace powerwatch;
struct MockClient {};
namespace {
MockClient client;
unsigned opens=0,writes=0,cleanups=0,inits=0;
std::int64_t clock_us=0,length=0;
int status=200;
bool partial=false,chunked=false,complete=true,cleanup=true,late=false;
std::string_view response=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
std::size_t offset=0;
bool explicit_chunk=false, both=false, duplicate=false, missing_header=false;
const char* length_override=nullptr;
bool null_length=false;
esp_http_client_config_t config{};
std::string_view expected_method="sendMessage";
enum class Fault { none, init, open, write, headers, read, cleanup, rollback, negative };
Fault fault=Fault::none;
bool revoked=false;
void stage(Fault current) {
    if (fault==current) revoked=true;
}
bool live(void*) { return !revoked; }
void reset() {
    opens=writes=cleanups=inits=0; expected_method="sendMessage";
    fault=Fault::none; revoked=false; length_override=nullptr; null_length=false;
    clock_us=0; length=static_cast<std::int64_t>(response.size());
    status=200; explicit_chunk=both=duplicate=missing_header=false; partial=chunked=late=false; complete=cleanup=true; offset=0;
}
}
std::int64_t esp_timer_get_time() { return clock_us; }
esp_err_t esp_crt_bundle_attach(void*) { return ESP_OK; }
esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* cfg) {
    ++inits; config=*cfg; stage(Fault::init);
    assert(cfg->method==HTTP_METHOD_POST && cfg->transport_type==HTTP_TRANSPORT_OVER_SSL);
    assert(cfg->crt_bundle_attach && !cfg->skip_cert_common_name_check);
    assert(cfg->disable_auto_redirect && cfg->max_authorization_retries==-1);
    assert(std::string_view(cfg->url)==std::string("https://api.telegram.org/bot1:fixture/")+std::string(expected_method));
    return &client;
}
esp_err_t esp_http_client_set_header(esp_http_client_handle_t,const char* key,const char* val) {
    assert(std::string_view(key)=="Content-Type" && std::string_view(val)=="application/json");
    return ESP_OK;
}
esp_err_t esp_http_client_open(esp_http_client_handle_t,int n) {
    assert(n>0); ++opens; stage(Fault::open);
    if (fault==Fault::rollback) clock_us=1000;
    return ESP_OK;
}
int esp_http_client_write(esp_http_client_handle_t,const char* data,int n) {
    ++writes; stage(Fault::write);
    if (fault==Fault::rollback) clock_us=500;
    if (expected_method=="getMe") assert(std::string_view(data,n)=="{}");
    else if (expected_method=="getChatMember")
        assert(std::string_view(data,n)=="{\"chat_id\":-123,\"user_id\":1}");
    else assert(std::string_view(data,n).find("chat_id")!=std::string_view::npos);
    return partial?n-1:n;
}
std::int64_t esp_http_client_fetch_headers(esp_http_client_handle_t) {
    stage(Fault::headers);
    if (late) clock_us=10000000;
    const auto header=[](const char* key,const char* value) {
        esp_http_client_event_t event{};
        event.event_id=HTTP_EVENT_ON_HEADER; event.user_data=config.user_data;
        event.header_key=const_cast<char*>(key); event.header_value=const_cast<char*>(value);
        assert(config.event_handler(&event)==ESP_OK);
    };
    if (explicit_chunk) header("Transfer-Encoding","chunked");
    const auto decimal=std::to_string(length);
    const auto raw=null_length?nullptr:length_override?length_override:decimal.c_str();
    if ((!chunked && !missing_header) || both) header("Content-Length",raw);
    if (duplicate) header("Content-Length",raw);
    return length;
}
int esp_http_client_get_status_code(esp_http_client_handle_t) { return status; }
bool esp_http_client_is_chunked_response(esp_http_client_handle_t) { return chunked; }
int esp_http_client_read(esp_http_client_handle_t,char* data,int n) {
    stage(Fault::read);
    const auto left=response.size()-offset;
    if (!left) return 0;
    const auto count=left<static_cast<std::size_t>(n)?left:static_cast<std::size_t>(n);
    std::memcpy(data,response.data()+offset,count); offset+=count;
    return static_cast<int>(count);
}
bool esp_http_client_is_complete_data_received(esp_http_client_handle_t) { return complete; }
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t) {
    ++cleanups; stage(Fault::cleanup); return cleanup?ESP_OK:ESP_FAIL;
}
static void live_stage_faults(const BotRequest& r,const std::atomic_bool& cancel) {
    for (auto failure:{Fault::init,Fault::open,Fault::write,Fault::headers,
                       Fault::read,Fault::cleanup,Fault::rollback,Fault::negative}) {
        reset(); fault=failure;
        if (fault==Fault::negative) clock_us=-1;
        char body[512];
        std::memset(body,1,sizeof(body));
        const auto out=bot_post(r,"1:fixture",body,sizeof(body),true,true,
                                cancel,live,nullptr);
        assert(!out.authenticated_complete && !out.size && out.cleanup_ok);
        assert(inits==(fault==Fault::negative?0U:1U) && cleanups==inits);
        assert(writes==((fault==Fault::init || fault==Fault::open ||
                        fault==Fault::negative)?0U:1U));
        for (char c:body) assert(c==0);
    }
    std::puts("Telegram POST live stage gate: PASS (8 faults, no replay)");
}
static void content_length_faults(const BotRequest& r,const std::atomic_bool& cancel) {
    for (const char* invalid:{"", "0", "-1", "+54", " 54", "54 ", "54x",
                              "54,54", "16385", "18446744073709551616",
                              "000000000000000000001", "1"}) {
        reset(); length_override=invalid;
        char body[512];
        std::memset(body,1,sizeof(body));
        const auto out=bot_post(r,"1:fixture",body,sizeof(body),true,true,cancel);
        assert(!out.authenticated_complete && !out.size && out.cleanup_ok);
        assert(out.error==ESP_ERR_INVALID_RESPONSE && writes==1 && cleanups==1);
        assert(offset==0);
        for (char c:body) assert(c==0);
    }
    reset(); null_length=true;
    char body[512]{};
    auto out=bot_post(r,"1:fixture",body,sizeof(body),true,true,cancel);
    assert(!out.authenticated_complete && !out.size && offset==0);
    reset();
    const auto padded="0"+std::to_string(length);
    length_override=padded.c_str();
    out=bot_post(r,"1:fixture",body,sizeof(body),true,true,cancel);
    assert(out.authenticated_complete && out.size==response.size());
    std::puts("Telegram Content-Length: PASS (13 malformed/mismatched headers, bounded decimal)");
}
int main() {
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1; s.attempt=1;
    s.pending=MessageIntent::create; s.pending_sequence=1;
    BotRequest r{};
    assert(make_bot_request(s,"fixture",r));
    char body[512]{};
    const std::atomic_bool cancel{false};
    live_stage_faults(r,cancel);
    content_length_faults(r,cancel);
    reset();
    assert(!bot_post(r,"1:fixture",body,sizeof(body),false,true,cancel).authenticated_complete);
    assert(!bot_post(r,"1:bad/path",body,sizeof(body),true,true,cancel).authenticated_complete);
    assert(!inits);
    auto out=bot_post(r,"1:fixture",body,sizeof(body),true,true,cancel);
    assert(out.authenticated_complete && out.size==response.size() && out.status==200);
    assert(std::string_view(body,out.size)==response && writes==1 && cleanups==1);
    for (unsigned fault=0;fault<8;++fault) {
        reset();
        partial=fault==0; chunked=fault==1; complete=fault!=2; cleanup=fault!=3;
        if (fault==4) status=302;
        if (fault==5) length=513;
        if (fault==6) ++length;
        late=fault==7;
        std::memset(body,1,sizeof(body));
        out=bot_post(r,"1:fixture",body,sizeof(body),true,true,cancel);
        assert(!out.authenticated_complete && out.size==0);
        assert(opens==1 && writes==1 && cleanups==1);
        for (char c:body) assert(c==0);
    }
    reset(); status=429;
    out=bot_post(r,"1:fixture",body,sizeof(body),true,true,cancel);
    assert(out.authenticated_complete && out.status==429);
    reset(); chunked=explicit_chunk=true; length=0;
    out=bot_post(r,"1:fixture",body,sizeof(body),true,true,cancel);
    assert(out.authenticated_complete && out.size==response.size());
    // SDK completion flag is already set even while mock cached data remains.
    reset(); chunked=explicit_chunk=true; length=0;
    out=bot_post(r,"1:fixture",body,response.size(),true,true,cancel);
    assert(out.authenticated_complete && out.size==response.size());
    for (unsigned fault=0;fault<6;++fault) {
        reset();
        chunked=explicit_chunk=fault<4;
        if (chunked) length=0;
        if (fault==0) complete=false;
        if (fault==1) both=true;
        if (fault==2) explicit_chunk=false;
        if (fault==4) duplicate=true;
        if (fault==5) missing_header=true;
        const auto cap=fault==3?response.size()-1:sizeof(body);
        out=bot_post(r,"1:fixture",body,cap,true,true,cancel);
        assert(!out.authenticated_complete && out.size==0 && writes==1 && cleanups==1);
    }
    // One driver can authorize at most one POST, even after success.
    reset();
    bool admitted=false;
    const auto gate=[](void* context) { return *static_cast<bool*>(context); };
    {
        BotPostDriver denied("1:fixture",gate,&admitted,cancel);
        assert(!denied.post(r).authenticated_complete && !inits);
        admitted=true;
        assert(!denied.post(r).authenticated_complete && !inits);
    }
    {
        BotPostDriver driver("1:fixture",gate,&admitted,cancel);
        const auto result=driver.post(r);
        assert(result.authenticated_complete && result.body==response);
        assert(!driver.post(r).authenticated_complete && writes==1);
    }
    reset();
    struct Gate { unsigned calls=0; unsigned allowed=1; } g;
    const auto changing=[](void* context) {
        auto& state=*static_cast<Gate*>(context);
        return ++state.calls<=state.allowed;
    };
    {
        BotPostDriver driver("1:fixture",changing,&g,cancel);
        assert(!driver.post(r).authenticated_complete && !inits);
    }
    g={0,2};
    {
        BotPostDriver driver("1:fixture",changing,&g,cancel);
        assert(!driver.post(r).authenticated_complete && !inits && !writes);
    }
    reset(); expected_method="getMe";
    assert(bot_post(make_get_me(),"1:fixture",body,sizeof(body),true,true,cancel).authenticated_complete);
    assert(writes==1 && cleanups==1);
    reset(); expected_method="getChatMember";
    BotRequest member{};
    assert(make_get_member(-123,1,member));
    assert(bot_post(member,"1:fixture",body,sizeof(body),true,true,cancel).authenticated_complete);
    assert(writes==1 && cleanups==1);
    std::puts("Telegram POST adapter mock QA: PASS (TLS config, one write, bounds, uncertainty)");
}
