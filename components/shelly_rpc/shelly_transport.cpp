#include "shelly_transport.hpp"
#include "wifi_station.hpp"
#include "esp_http_client.h"
#include "esp_timer.h"
#include <cstdio>
#include <memory>
#include <new>

namespace powerwatch {
namespace {
constexpr std::size_t maximum = 4096;
constexpr std::int64_t budget_us = 3000000;

bool allowed(const IPv4& target, const std::atomic_bool& cancel,
             std::int64_t start) {
    return !cancel.load() && station_local_target(target) &&
           esp_timer_get_time() - start < budget_us;
}

esp_err_t receive(esp_http_client_handle_t client, ShellyResult& out,
                  const IPv4& target, const std::atomic_bool& cancel,
                  std::int64_t start) {
    if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
    auto rc = esp_http_client_open(client, 0);
    if (rc != ESP_OK) return rc;
    if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
    const auto length = esp_http_client_fetch_headers(client);
    out.status = esp_http_client_get_status_code(client);
    if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
    // Initial narrow profile: exact bounded Content-Length, no chunked
    // transfer, redirects, authentication challenges or compressed body.
    if (out.status != 200 || length <= 0 ||
        length > static_cast<std::int64_t>(maximum) ||
        esp_http_client_is_chunked_response(client))
        return ESP_ERR_INVALID_RESPONSE;
    std::unique_ptr<char[]> body(new (std::nothrow) char[static_cast<std::size_t>(length)]);
    if (!body) return ESP_ERR_NO_MEM;
    std::size_t used = 0;
    while (used < static_cast<std::size_t>(length)) {
        if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
        const auto remaining = static_cast<int>(length - used);
        const int n = esp_http_client_read(client, body.get() + used, remaining);
        if (n <= 0 || n > remaining) return ESP_ERR_INVALID_RESPONSE;
        used += static_cast<std::size_t>(n);
    }
    if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
    if (!esp_http_client_is_complete_data_received(client))
        return ESP_ERR_INVALID_RESPONSE;
    out.reading = decode_em_status({body.get(), used},
                                   static_cast<std::uint64_t>(start / 1000));
    return out.reading.result == ShellyDecode::ok ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}
}

ShellyResult read_shelly(const IPv4& target, bool opt_in,
                         const std::atomic_bool& cancel) {
    ShellyResult out{};
    const auto start = esp_timer_get_time();
    if (!opt_in || !private_target(target) || !allowed(target, cancel, start)) {
        out.error = ESP_ERR_INVALID_STATE;
        return out;
    }
    char url[64]{};
    const auto n = std::snprintf(url, sizeof(url),
        "http://%u.%u.%u.%u/rpc/EM.GetStatus?id=0",
        static_cast<unsigned>(target[0]), static_cast<unsigned>(target[1]),
        static_cast<unsigned>(target[2]), static_cast<unsigned>(target[3]));
    if (n <= 0 || n >= static_cast<int>(sizeof(url))) {
        out.error = ESP_ERR_INVALID_ARG;
        return out;
    }
    esp_http_client_config_t cfg{};
    cfg.url = url;
    cfg.method = HTTP_METHOD_GET;
    cfg.transport_type = HTTP_TRANSPORT_OVER_TCP;
    cfg.disable_auto_redirect = true;
    cfg.max_authorization_retries = -1;
    cfg.timeout_ms = 1000;
    cfg.buffer_size = 1024;
    cfg.buffer_size_tx = 512;
    auto client = esp_http_client_init(&cfg);
    if (!client) {
        out.error = ESP_ERR_NO_MEM;
        return out;
    }
    out.error = receive(client, out, target, cancel, start);
    out.cleanup_ok = esp_http_client_cleanup(client) == ESP_OK;
    if (!out.cleanup_ok || out.error != ESP_OK || !allowed(target, cancel, start)) {
        if (out.error == ESP_OK) out.error = ESP_FAIL;
        out.reading.observation = {};
    }
    return out;
}
}
