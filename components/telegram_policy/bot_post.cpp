#include "bot_post.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include "secure_wipe.hpp"
#include <cstring>
#include <strings.h>

namespace powerwatch {
namespace {
constexpr std::int64_t budget_us=10000000;
constexpr std::int64_t upload_budget_us=40000000;
bool request_valid(const BotRequest& r) {
    return (r.method=="sendMessage"||r.method=="editMessageText"||
            r.method=="getMe"||r.method=="getChatMember"||
            r.method=="getUpdates") &&
           r.size>0 && r.size<r.json.size() && r.json[r.size]==0 &&
           std::memchr(r.json.data(),0,r.size)==nullptr;
}
bool upload_valid(const BotUpload& u) {
    return (u.method=="sendPhoto"||u.method=="sendDocument") && u.content_type && u.size && u.size<=bot_upload_limit && u.write;
}
bool write_json(const void* source,BotSink sink,void* context) {
    const auto& r=*static_cast<const BotRequest*>(source);
    return sink(context,reinterpret_cast<const std::uint8_t*>(r.json.data()),r.size);
}
bool allowed(const std::atomic_bool& cancel,std::int64_t deadline) {
    return !cancel.load() && esp_timer_get_time()<deadline;
}
struct Outgoing {
    esp_http_client_handle_t client;
    const std::atomic_bool& cancel;
    std::int64_t deadline;
    std::size_t left;
};
bool send_piece(void* context,const std::uint8_t* bytes,std::size_t size) {
    auto& out=*static_cast<Outgoing*>(context);
    const auto n=static_cast<int>(size);
    if (size>out.left || !allowed(out.cancel,out.deadline) ||
        esp_http_client_write(out.client,reinterpret_cast<const char*>(bytes),n)!=n) return false;
    out.left-=size;
    return true;
}
struct Framing {
    bool transfer_seen=false, chunked=false, length_seen=false, invalid=false;
};
esp_err_t capture_header(esp_http_client_event_t* e) {
    auto& f=*static_cast<Framing*>(e->user_data);
    if (e->event_id!=HTTP_EVENT_ON_HEADER || !e->header_key) return ESP_OK;
    if (strcasecmp(e->header_key,"Transfer-Encoding")==0) {
        if (f.transfer_seen || !e->header_value) f.invalid=true;
        f.transfer_seen=true;
        f.chunked=e->header_value && strcasecmp(e->header_value,"chunked")==0;
        if (!f.chunked) f.invalid=true;
    } else if (strcasecmp(e->header_key,"Content-Length")==0) {
        if (f.length_seen || !e->header_value) f.invalid=true;
        f.length_seen=true;
    }
    if (f.transfer_seen && f.length_seen) f.invalid=true;
    return ESP_OK;
}
esp_err_t read_chunked(esp_http_client_handle_t client,char* body,std::size_t cap,
                       BotPostResult& out,const std::atomic_bool& cancel,
                       std::int64_t deadline,const Framing& framing) {
    // A complete parser can still have cached decoded body bytes. Drain
    // until zero, including a one-byte overflow probe at the exact limit.
    while (allowed(cancel,deadline) && !framing.invalid) {
        char extra=0;
        const bool full=out.size==cap;
        const int wanted=full?1:static_cast<int>(cap-out.size);
        const int n=esp_http_client_read(client,full?&extra:body+out.size,wanted);
        if (n<0 || n>wanted || (full && n)) return ESP_ERR_INVALID_RESPONSE;
        if (!n)
            return out.size && !framing.invalid && allowed(cancel,deadline) &&
                   esp_http_client_is_complete_data_received(client)
                   ? ESP_OK:ESP_ERR_INVALID_RESPONSE;
        out.size+=static_cast<std::size_t>(n);
    }
    return ESP_ERR_TIMEOUT;
}
esp_err_t transfer(esp_http_client_handle_t client,const BotUpload& r,
                   char* body,std::size_t cap,BotPostResult& out,
                   const std::atomic_bool& cancel,std::int64_t deadline,const Framing& framing) {
    if (!allowed(cancel,deadline)) return ESP_ERR_TIMEOUT;
    const auto rc=esp_http_client_open(client,static_cast<int>(r.size));
    if (rc!=ESP_OK) return rc;
    if (!allowed(cancel,deadline)) return ESP_ERR_TIMEOUT;
    Outgoing outgoing{client,cancel,deadline,r.size};
    if (!r.write(r.source,send_piece,&outgoing) || outgoing.left)
        return ESP_ERR_INVALID_RESPONSE;
    if (!allowed(cancel,deadline)) return ESP_ERR_TIMEOUT;
    const auto length=esp_http_client_fetch_headers(client);
    out.status=esp_http_client_get_status_code(client);
    if (!allowed(cancel,deadline)) return ESP_ERR_TIMEOUT;
    if (out.status<200 || out.status>=600 ||
        (out.status>=300 && out.status<400) ||
        framing.invalid || length<0)
        return ESP_ERR_INVALID_RESPONSE;
    if (esp_http_client_is_chunked_response(client)) {
        if (!framing.chunked || framing.length_seen || length!=0)
            return ESP_ERR_INVALID_RESPONSE;
        return read_chunked(client,body,cap,out,cancel,deadline,framing);
    }
    if (framing.transfer_seen || !framing.length_seen ||
        length<=0 || length>static_cast<std::int64_t>(cap))
        return ESP_ERR_INVALID_RESPONSE;
    const auto total=static_cast<std::size_t>(length);
    while (out.size<total) {
        if (!allowed(cancel,deadline)) return ESP_ERR_TIMEOUT;
        const auto remaining=static_cast<int>(total-out.size);
        const int received=esp_http_client_read(client,body+out.size,remaining);
        if (received<=0 || received>remaining) return ESP_ERR_INVALID_RESPONSE;
        out.size+=static_cast<std::size_t>(received);
    }
    return !framing.invalid && allowed(cancel,deadline) && esp_http_client_is_complete_data_received(client)
           ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}
BotPostResult post(const BotUpload& request,bool valid,std::int64_t budget,
                   std::string_view token,char* body,std::size_t capacity,
                   bool network,bool time,const std::atomic_bool& cancel) {
    BotPostResult out{};
    if (!network || !time || cancel.load()) {
        out.error=ESP_ERR_INVALID_STATE;
        return out;
    }
    if (!body || !capacity || capacity>bot_body_limit ||
        !valid || !bot_token_id(token)) {
        out.error=ESP_ERR_INVALID_ARG;
        return out;
    }
    const auto deadline=esp_timer_get_time()+budget;
    char url[192]{};
    const int n=std::snprintf(url,sizeof(url),"https://api.telegram.org/bot%.*s/%.*s",
        static_cast<int>(token.size()),token.data(),
        static_cast<int>(request.method.size()),request.method.data());
    if (n<=0 || n>=static_cast<int>(sizeof(url))) {
        secure_wipe(url,sizeof(url));
        out.error=ESP_ERR_INVALID_ARG;
        return out;
    }
    Framing framing{};
    esp_http_client_config_t cfg{};
    cfg.url=url; cfg.method=HTTP_METHOD_POST;
    cfg.transport_type=HTTP_TRANSPORT_OVER_SSL;
    cfg.crt_bundle_attach=esp_crt_bundle_attach;
    cfg.skip_cert_common_name_check=false;
    cfg.disable_auto_redirect=true; cfg.max_authorization_retries=-1;
    cfg.timeout_ms=5000;  // per socket wait; whole request stays within the budget
    cfg.buffer_size=1024; cfg.buffer_size_tx=1024;
    cfg.event_handler=capture_header; cfg.user_data=&framing;
    auto client=esp_http_client_init(&cfg);
    if (client) {
        out.error=esp_http_client_set_header(client,"Content-Type",request.content_type);
        if (out.error==ESP_OK) out.error=transfer(client,request,body,capacity,out,cancel,deadline,framing);
        out.cleanup_ok=esp_http_client_cleanup(client)==ESP_OK;
    } else out.error=ESP_ERR_NO_MEM;
    secure_wipe(url,sizeof(url));
    out.authenticated_complete=out.error==ESP_OK && out.cleanup_ok && allowed(cancel,deadline);
    if (!out.authenticated_complete) {
        secure_wipe(body,capacity);
        out.size=0;
        if (out.error==ESP_OK) out.error=ESP_FAIL;
    }
    return out;
}
}

BotPostResult bot_post(const BotRequest& request,std::string_view token,
                       char* body,std::size_t capacity,bool network,bool time,
                       const std::atomic_bool& cancel) {
    const BotUpload upload{request.method,"application/json",request.size,write_json,&request};
    return post(upload,request_valid(request),budget_us,token,body,capacity,network,time,cancel);
}

BotPostResult bot_upload(const BotUpload& upload,std::string_view token,
                         char* body,std::size_t capacity,bool network,bool time,
                         const std::atomic_bool& cancel) {
    return post(upload,upload_valid(upload),upload_budget_us,token,body,capacity,network,time,cancel);
}
}
