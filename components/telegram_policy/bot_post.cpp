#include "bot_post.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include <cstring>

namespace powerwatch {
namespace {
constexpr std::int64_t budget_us=10000000;
void wipe(char* ptr,std::size_t n) {
    auto* p=static_cast<volatile char*>(ptr);
    while (n--) *p++=0;
}
bool token_valid(std::string_view token) {
    const auto colon=token.find(':');
    if (token.size()>128 || colon==token.npos || !colon || colon>20 ||
        colon+1==token.size()) return false;
    for (std::size_t i=0;i<colon;++i)
        if (token[i]<'0'||token[i]>'9') return false;
    for (std::size_t i=colon+1;i<token.size();++i) {
        const char c=token[i];
        if (!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||
              (c>='0'&&c<='9')||c=='-'||c=='_')) return false;
    }
    return true;
}
bool request_valid(const BotRequest& r) {
    return (r.method=="sendMessage"||r.method=="editMessageText") &&
           r.size>0 && r.size<r.json.size() && r.json[r.size]==0 &&
           std::memchr(r.json.data(),0,r.size)==nullptr;
}
bool allowed(const std::atomic_bool& cancel,std::int64_t start) {
    const auto now=esp_timer_get_time();
    return !cancel.load() && now>=start && now-start<budget_us;
}
esp_err_t transfer(esp_http_client_handle_t client,const BotRequest& r,
                   char* body,std::size_t cap,BotPostResult& out,
                   const std::atomic_bool& cancel,std::int64_t start) {
    if (!allowed(cancel,start)) return ESP_ERR_TIMEOUT;
    const auto n=static_cast<int>(r.size);
    auto rc=esp_http_client_open(client,n);
    if (rc!=ESP_OK) return rc;
    if (!allowed(cancel,start)) return ESP_ERR_TIMEOUT;
    if (esp_http_client_write(client,r.json.data(),n)!=n)
        return ESP_ERR_INVALID_RESPONSE;
    if (!allowed(cancel,start)) return ESP_ERR_TIMEOUT;
    const auto length=esp_http_client_fetch_headers(client);
    out.status=esp_http_client_get_status_code(client);
    if (!allowed(cancel,start)) return ESP_ERR_TIMEOUT;
    if (out.status<200 || out.status>=600 ||
        (out.status>=300 && out.status<400) ||
        length<=0 || length>static_cast<std::int64_t>(cap) ||
        esp_http_client_is_chunked_response(client))
        return ESP_ERR_INVALID_RESPONSE;
    const auto total=static_cast<std::size_t>(length);
    while (out.size<total) {
        if (!allowed(cancel,start)) return ESP_ERR_TIMEOUT;
        const auto remaining=static_cast<int>(total-out.size);
        const int received=esp_http_client_read(client,body+out.size,remaining);
        if (received<=0 || received>remaining) return ESP_ERR_INVALID_RESPONSE;
        out.size+=static_cast<std::size_t>(received);
    }
    return allowed(cancel,start) && esp_http_client_is_complete_data_received(client)
           ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}
}

BotPostResult bot_post(const BotRequest& request,std::string_view token,
                       char* body,std::size_t capacity,bool network,bool time,
                       const std::atomic_bool& cancel) {
    BotPostResult out{};
    if (!network || !time || cancel.load()) {
        out.error=ESP_ERR_INVALID_STATE;
        return out;
    }
    if (!body || !capacity || capacity>bot_body_limit ||
        !request_valid(request) || !token_valid(token)) {
        out.error=ESP_ERR_INVALID_ARG;
        return out;
    }
    const auto start=esp_timer_get_time();
    char url[192]{};
    const int n=std::snprintf(url,sizeof(url),"https://api.telegram.org/bot%.*s/%.*s",
        static_cast<int>(token.size()),token.data(),
        static_cast<int>(request.method.size()),request.method.data());
    if (n<=0 || n>=static_cast<int>(sizeof(url))) {
        wipe(url,sizeof(url));
        out.error=ESP_ERR_INVALID_ARG;
        return out;
    }
    esp_http_client_config_t cfg{};
    cfg.url=url; cfg.method=HTTP_METHOD_POST;
    cfg.transport_type=HTTP_TRANSPORT_OVER_SSL;
    cfg.crt_bundle_attach=esp_crt_bundle_attach;
    cfg.skip_cert_common_name_check=false;
    cfg.disable_auto_redirect=true; cfg.max_authorization_retries=-1;
    cfg.timeout_ms=1000; cfg.buffer_size=1024; cfg.buffer_size_tx=1024;
    auto client=esp_http_client_init(&cfg);
    if (client) {
        out.error=esp_http_client_set_header(client,"Content-Type","application/json");
        if (out.error==ESP_OK) out.error=transfer(client,request,body,capacity,out,cancel,start);
        out.cleanup_ok=esp_http_client_cleanup(client)==ESP_OK;
    } else out.error=ESP_ERR_NO_MEM;
    wipe(url,sizeof(url));
    out.authenticated_complete=out.error==ESP_OK && out.cleanup_ok && allowed(cancel,start);
    if (!out.authenticated_complete) {
        wipe(body,capacity);
        out.size=0;
        if (out.error==ESP_OK) out.error=ESP_FAIL;
    }
    return out;
}
}
