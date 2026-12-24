#include "outage_fetch.hpp"
#include "outage_mirror.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include <algorithm>
#include <cstring>
#include <memory>
#include <new>
#include <strings.h>

namespace powerwatch::schedule {
namespace {
constexpr char url[] =
    "https://raw.githubusercontent.com/uapowerguardkit/outage-data-ua/main/data/kyiv.json";
constexpr std::int64_t budget_us = 30000000;
constexpr std::size_t piece_size = 1024;
constexpr std::size_t max_file = 1024 * 1024;

// Keeps the ETag header of the answer. One that is too long is ignored.
esp_err_t capture_version(esp_http_client_event_t* event) {
    if (event->event_id != HTTP_EVENT_ON_HEADER || !event->header_key || !event->header_value ||
        strcasecmp(event->header_key, "ETag") != 0)
        return ESP_OK;
    auto& version = *static_cast<FileVersion*>(event->user_data);
    const std::string_view value(event->header_value);
    version.fill(0);
    if (value.size() < version.size()) std::copy(value.begin(), value.end(), version.begin());
    return ESP_OK;
}

// Everything that is too big for the stack of a small task.
struct Download {
    explicit Download(std::string_view group) : parser(group) {}
    OutageMirrorParser parser;
    FileVersion version{};
    std::array<char, piece_size> piece{};
};

esp_err_t read_file(esp_http_client_handle_t client, Download& file, std::int64_t start,
                    const std::atomic_bool& cancel) {
    std::size_t total = 0;
    while (!cancel.load() && esp_timer_get_time() - start < budget_us) {
        const int n = esp_http_client_read(client, file.piece.data(),
                                           static_cast<int>(file.piece.size()));
        if (n < 0) return ESP_FAIL;
        if (n == 0)
            return esp_http_client_is_complete_data_received(client) ? ESP_OK
                                                                     : ESP_ERR_INVALID_RESPONSE;
        total += static_cast<std::size_t>(n);
        if (total > max_file || !file.parser.feed(file.piece.data(), static_cast<std::size_t>(n)))
            return ESP_ERR_INVALID_RESPONSE;
    }
    return ESP_ERR_TIMEOUT;
}

// Sends the request. ESP_OK means a complete new file or "not changed".
esp_err_t transfer(esp_http_client_handle_t client, const FileVersion& known, Download& file,
                   int& status, const std::atomic_bool& cancel) {
    const auto start = esp_timer_get_time();
    if (known[0]) {
        const auto rc = esp_http_client_set_header(client, "If-None-Match", known.data());
        if (rc != ESP_OK) return rc;
    }
    const auto rc = esp_http_client_open(client, 0);
    if (rc != ESP_OK) return rc;
    if (esp_http_client_fetch_headers(client) < 0) return ESP_FAIL;
    status = esp_http_client_get_status_code(client);
    if (status == 304 && known[0]) return ESP_OK;
    return status == 200 ? read_file(client, file, start, cancel) : ESP_ERR_INVALID_RESPONSE;
}
}  // namespace

FetchResult fetch_outage_plan(std::string_view group, FileVersion& version, OutagePlan& plan,
                              const std::atomic_bool& cancel) {
    FetchResult out{};
    std::unique_ptr<Download> file(new (std::nothrow) Download(group));
    if (!file) {
        out.error = ESP_ERR_NO_MEM;
        return out;
    }
    esp_http_client_config_t cfg{};
    cfg.url = url;
    cfg.method = HTTP_METHOD_GET;
    cfg.transport_type = HTTP_TRANSPORT_OVER_SSL;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.disable_auto_redirect = true;
    cfg.timeout_ms = 5000;  // per socket wait; the whole request has budget_us
    cfg.buffer_size = 1024;
    cfg.buffer_size_tx = 1024;
    cfg.event_handler = capture_version;
    cfg.user_data = &file->version;
    auto client = esp_http_client_init(&cfg);
    if (!client) {
        out.error = ESP_ERR_NO_MEM;
        return out;
    }
    out.error = transfer(client, version, *file, out.status, cancel);
    out.cleanup_ok = esp_http_client_cleanup(client) == ESP_OK;
    if (out.error != ESP_OK || out.status != 200) return out;
    if (file->parser.finish(plan)) version = file->version;
    else out.error = ESP_ERR_INVALID_RESPONSE;
    return out;
}
}  // namespace powerwatch::schedule
