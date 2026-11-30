#include "shelly_transport.hpp"
#include "shelly_digest.hpp"
#include "mbedtls/sha256.h"
#include "esp_random.h"
#include <cstring>
#include <strings.h>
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

struct ChallengeCapture {
    std::array<char, 513> value{};
    std::size_t length = 0;
    bool invalid = false;
    bool seen = false;
};

esp_err_t capture(esp_http_client_event_t* event) {
    if (event->event_id != HTTP_EVENT_ON_HEADER || !event->header_key ||
        strcasecmp(event->header_key, "WWW-Authenticate") != 0) return ESP_OK;
    auto& c = *static_cast<ChallengeCapture*>(event->user_data);
    if (c.seen || !event->header_value) {
        c.invalid = true;
        return ESP_FAIL;
    }
    c.seen = true;
    c.length = strnlen(event->header_value, c.value.size());
    if (c.length >= c.value.size()) {
        c.invalid = true;
        return ESP_FAIL;
    }
    std::memcpy(c.value.data(), event->header_value, c.length);
    return ESP_OK;
}

bool sha256(std::string_view text, DigestHex& out) {
    unsigned char bytes[32]{};
    const auto rc = mbedtls_sha256(reinterpret_cast<const unsigned char*>(text.data()),
                                  text.size(), bytes, 0);
    if (rc == 0)
        for (unsigned i=0; i<32; ++i)
            std::snprintf(out.data()+i*2, 3, "%02x", bytes[i]);
    wipe_digest(bytes, sizeof(bytes));
    return rc == 0;
}

bool authorization(const ChallengeCapture& c, ShellyAuth auth, DigestHeader& header) {
    DigestChallenge challenge{};
    if (c.invalid || !c.seen ||
        !parse_digest({c.value.data(), c.length}, auth.realm, challenge)) return false;
    char nonce[33]{};
    for (unsigned i=0; i<4; ++i)
        std::snprintf(nonce+i*8, 9, "%08lx", static_cast<unsigned long>(esp_random()));
    const auto result = make_digest(challenge, auth.password, nonce, sha256, header);
    wipe_digest(nonce, sizeof(nonce));
    return result;
}

bool allowed(const IPv4& target, const std::atomic_bool& cancel,
             std::int64_t start) {
    return !cancel.load() && station_local_target(target) &&
           esp_timer_get_time() - start < budget_us;
}

esp_err_t receive(esp_http_client_handle_t client, ShellyResult& out,
                  const IPv4& target, const std::atomic_bool& cancel,
                  std::int64_t start, bool challenge_only) {
    if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
    auto rc = esp_http_client_open(client, 0);
    if (rc != ESP_OK) return rc;
    if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
    const auto length = esp_http_client_fetch_headers(client);
    out.status = esp_http_client_get_status_code(client);
    if (!allowed(target, cancel, start)) return ESP_ERR_TIMEOUT;
    if (challenge_only) return out.status == 401 ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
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
ShellyResult request(const char* url, const IPv4& target,
                     const std::atomic_bool& cancel, std::int64_t start,
                     ChallengeCapture& challenge, bool challenge_only,
                     const DigestHeader* header) {
    ShellyResult out{};
    if (!allowed(target, cancel, start)) {
        out.error = ESP_ERR_TIMEOUT;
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
    cfg.buffer_size_tx = 1024;
    cfg.event_handler = capture;
    cfg.user_data = &challenge;
    auto client = esp_http_client_init(&cfg);
    if (!client) {
        out.error = ESP_ERR_NO_MEM;
        return out;
    }
    if (header) out.error = esp_http_client_set_header(client, "Authorization", header->data());
    else out.error = ESP_OK;
    if (out.error == ESP_OK)
        out.error = receive(client, out, target, cancel, start, challenge_only);
    out.cleanup_ok = esp_http_client_cleanup(client) == ESP_OK;
    if (!out.cleanup_ok || out.error != ESP_OK || !allowed(target, cancel, start)) {
        if (out.error == ESP_OK) out.error = ESP_FAIL;
        out.reading.observation = {};
    }
    return out;
}
}

ShellyResult read_shelly(const IPv4& target, bool opt_in,
                         const std::atomic_bool& cancel, ShellyAuth auth) {
    ShellyResult out{};
    const auto start = esp_timer_get_time();
    if (!opt_in || !private_target(target) || !allowed(target, cancel, start)) {
        out.error = ESP_ERR_INVALID_STATE;
        return out;
    }
    if ((auth.required && (auth.realm.empty() || auth.password.empty())) ||
        (!auth.required && (!auth.realm.empty() || !auth.password.empty()))) {
        out.error = ESP_ERR_INVALID_ARG;
        return out;
    }
    char url[64]{};
    const auto n = std::snprintf(url, sizeof(url),
        "http://%u.%u.%u.%u%s",
        static_cast<unsigned>(target[0]), static_cast<unsigned>(target[1]),
        static_cast<unsigned>(target[2]), static_cast<unsigned>(target[3]), shelly_uri);
    if (n <= 0 || n >= static_cast<int>(sizeof(url))) {
        out.error = ESP_ERR_INVALID_ARG;
        return out;
    }
    ChallengeCapture challenge{};
    out = request(url, target, cancel, start, challenge, auth.required, nullptr);
    if (!auth.required || out.error != ESP_OK || !out.cleanup_ok) return out;
    DigestHeader header{};
    if (!authorization(challenge, auth, header)) {
        out.error = ESP_ERR_INVALID_RESPONSE;
        return out;
    }
    ChallengeCapture second{};
    out = request(url, target, cancel, start, second, false, &header);
    wipe_digest(header.data(), header.size());
    return out;
}
}
