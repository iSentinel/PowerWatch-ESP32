#include "https_transport.hpp"
#include "https_policy.hpp"
#include "retry_after.hpp"
#include "reply_token.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstring>
#include <strings.h>

namespace powerwatch {
namespace {
constexpr std::int64_t budget_us = 10000000;
struct Context {
    ResponseBudget body;
    OkReply reply;
    std::uint64_t retry_ms = 0;
    bool redirect = false;
    bool complete = false;
    bool invalid = false;
};

esp_err_t on_event(esp_http_client_event_t* event) {
    auto& context = *static_cast<Context*>(event->user_data);
    if (event->event_id == HTTP_EVENT_ON_DATA) {
        if (context.complete || event->data_len < 0 ||
            (event->data_len != 0 && !event->data) ||
            !context.body.accept(static_cast<std::size_t>(event->data_len))) {
            context.invalid = true;
            return ESP_FAIL;
        }
        context.reply.consume(static_cast<const char*>(event->data),
                              static_cast<std::size_t>(event->data_len));
    } else if (event->event_id == HTTP_EVENT_REDIRECT) {
        context.redirect = true;
    } else if (event->event_id == HTTP_EVENT_ON_FINISH) {
        if (context.complete) context.invalid = true;
        context.complete = true;
    } else if (event->event_id == HTTP_EVENT_ON_HEADER &&
               event->header_key && event->header_value &&
               strcasecmp(event->header_key, "Retry-After") == 0) {
        const auto size = strnlen(event->header_value, 21);
        const auto value = retry_after_ms({event->header_value, size});
        if (value > context.retry_ms) context.retry_ms = value;
    }
    return ESP_OK;
}

struct Deadline {
    std::int64_t start;
    std::int64_t last;
    bool valid() {
        const auto now = esp_timer_get_time();
        if (start < 0 || now < last || now - start >= budget_us)
            return false;
        last = now;
        return true;
    }
};

bool allowed(Deadline& deadline,const std::atomic_bool& cancel,HttpsLiveGate gate) {
    return !cancel.load() && deadline.valid() && (!gate || gate());
}

bool pending(esp_err_t rc) {
    return rc == ESP_ERR_HTTP_EAGAIN || rc == ESP_ERR_HTTP_CONNECTING;
}

esp_err_t perform(esp_http_client_handle_t client, Context& context,
                  const std::atomic_bool& cancel, Deadline& deadline,HttpsLiveGate gate) {
    while (allowed(deadline,cancel,gate)) {
        const auto rc = esp_http_client_perform(client);
        if (!allowed(deadline,cancel,gate)) return ESP_ERR_TIMEOUT;
        if (context.invalid || context.body.failed() || context.redirect)
            return ESP_ERR_INVALID_RESPONSE;
        if (!pending(rc)) return rc;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    return ESP_ERR_TIMEOUT;
}
}

HttpsResult https_get(const char* url, bool network_ready, bool trusted_time,
                      const std::atomic_bool& cancel,HttpsLiveGate gate) {
    HttpsResult result{};
    if (!url || !network_ready || !trusted_time || cancel.load() || (gate && !gate())) {
        result.error = ESP_ERR_INVALID_STATE;
        result.cleanup_ok = true;
        return result;
    }
    const auto length = strnlen(url, 513);
    if (!https_endpoint_valid({url, length})) {
        result.error = ESP_ERR_INVALID_ARG;
        result.rejected = result.cleanup_ok = true;
        return result;
    }
    const auto start = esp_timer_get_time();
    if (start < 0) {
        result.error = ESP_ERR_INVALID_STATE;
        result.cleanup_ok = true;
        return result;
    }
    Deadline deadline{start,start};
    Context context{};
    esp_http_client_config_t config{};
    config.url = url;
    config.method = HTTP_METHOD_GET;
    config.transport_type = HTTP_TRANSPORT_OVER_SSL;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.skip_cert_common_name_check = false;
    config.disable_auto_redirect = true;
    config.max_authorization_retries = -1;
    config.is_async = true;
    config.timeout_ms = 1000;
    config.buffer_size = 1024;
    config.buffer_size_tx = 1024;
    config.event_handler = on_event;
    config.user_data = &context;
    auto client = esp_http_client_init(&config);
    if (!client) {
        result.error = ESP_ERR_NO_MEM;
        result.cleanup_ok = true;
        return result;
    }
    result.error = perform(client, context, cancel, deadline,gate);
    result.status = esp_http_client_get_status_code(client);
    result.body_bytes = context.body.used();
    result.body_exact_ok = context.complete && !context.invalid &&
                           !context.body.failed() && context.reply.matches();
    result.retry_after_ms = context.retry_ms;
    result.rejected = context.redirect || context.invalid || context.body.failed();
    if (result.error == ESP_OK && !context.complete)
        result.error = ESP_ERR_INVALID_RESPONSE;
    result.cleanup_ok = esp_http_client_cleanup(client) == ESP_OK;
    if (result.error == ESP_OK && !allowed(deadline,cancel,gate))
        result.error = ESP_ERR_TIMEOUT;
    if (result.error != ESP_OK || !result.cleanup_ok) {
        result.body_exact_ok = false;
        result.retry_after_ms = 0;
    }
    return result;
}
}
