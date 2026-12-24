// Host test for the schedule download: HTTPS settings, the "not changed"
// answer, and failures. A failure must keep the old schedule and version.
#include "outage_fetch.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace powerwatch::schedule;

struct MockClient {};

namespace {
// 2026-12-24 00:00 in Kyiv (winter, UTC+2).
constexpr std::int64_t midnight = 1798063200;

// What the pretended server does in one request.
struct Server {
    int status = 200;
    std::string body;
    std::string version = "\"new\"";
    esp_err_t open = ESP_OK;
    bool headers = true, complete = true, read_fails = false, cleanup = true;
    std::int64_t read_time_us = 0;
    // What the code under test did.
    std::string asked_version;
    std::size_t sent = 0;
    unsigned cleanups = 0;
};

MockClient client;
Server server;
esp_http_client_config_t config{};
std::int64_t clock_us = 0;

std::string file(const char* last_hour = "no") {
    std::string hours;
    for (int hour = 1; hour < 24; ++hour) hours += "\"" + std::to_string(hour) + "\": \"yes\", ";
    return "{\"regionId\": \"kyiv\", \"fact\": {\"data\": {\"" + std::to_string(midnight) +
           "\": {\"GPV1.1\": {" + hours + "\"24\": \"" + last_hour +
           "\"}}}}, \"attention\": null, \"lastUpdateStatus\": {\"status\": \"parsed\", "
           "\"ok\": true}, \"meta\": {\"schemaVersion\": \"1.0.0\"}}";
}
}  // namespace

std::int64_t esp_timer_get_time() { return clock_us; }
esp_err_t esp_crt_bundle_attach(void*) { return ESP_OK; }

esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* cfg) {
    config = *cfg;
    assert(std::string(cfg->url).rfind("https://raw.githubusercontent.com/", 0) == 0);
    assert(cfg->method == HTTP_METHOD_GET && cfg->transport_type == HTTP_TRANSPORT_OVER_SSL);
    assert(cfg->crt_bundle_attach && !cfg->skip_cert_common_name_check);
    assert(cfg->disable_auto_redirect && cfg->timeout_ms == 5000);
    return &client;
}

esp_err_t esp_http_client_set_header(esp_http_client_handle_t, const char* key, const char* value) {
    assert(std::string(key) == "If-None-Match");
    server.asked_version = value;
    return ESP_OK;
}

esp_err_t esp_http_client_open(esp_http_client_handle_t, int size) {
    assert(size == 0);
    return server.open;
}

std::int64_t esp_http_client_fetch_headers(esp_http_client_handle_t) {
    if (!server.headers) return -1;
    char key[] = "etag";
    esp_http_client_event_t event{};
    event.event_id = HTTP_EVENT_ON_HEADER;
    event.user_data = config.user_data;
    event.header_key = key;
    event.header_value = server.version.data();
    assert(config.event_handler(&event) == ESP_OK);
    return static_cast<std::int64_t>(server.body.size());
}

int esp_http_client_get_status_code(esp_http_client_handle_t) { return server.status; }

int esp_http_client_read(esp_http_client_handle_t, char* data, int size) {
    clock_us += server.read_time_us;
    if (server.read_fails) return -1;
    const auto n = std::min(server.body.size() - server.sent, static_cast<std::size_t>(size));
    std::memcpy(data, server.body.data() + server.sent, n);
    server.sent += n;
    return static_cast<int>(n);
}

bool esp_http_client_is_complete_data_received(esp_http_client_handle_t) { return server.complete; }

esp_err_t esp_http_client_cleanup(esp_http_client_handle_t) {
    ++server.cleanups;
    return server.cleanup ? ESP_OK : ESP_FAIL;
}

namespace {
Server answer(const std::string& body) {
    Server out;
    out.body = body;
    return out;
}

FetchResult fetch(const Server& next, FileVersion& version, OutagePlan& plan, bool cancelled = false) {
    server = next;
    clock_us = 0;
    const std::atomic_bool cancel{cancelled};
    const auto result = fetch_outage_plan("1.1", version, plan, cancel);
    assert(server.cleanups == 1);
    return result;
}

void updates() {
    OutagePlan plan{};
    FileVersion version{};
    assert(fetch(answer(file()), version, plan).error == ESP_OK);
    assert(server.asked_version.empty() && std::string(version.data()) == "\"new\"");
    assert(plan.count == 1 && plan.days[0].slots[47] == Slot::scheduled_off);
    // The same file again: the server is asked by version and sends no body.
    Server same;
    same.status = 304;
    const auto result = fetch(same, version, plan);
    assert(result.error == ESP_OK && result.status == 304 && server.asked_version == "\"new\"");
    assert(plan.count == 1 && std::string(version.data()) == "\"new\"");
    // A version that does not fit is not kept, so the next file is read in full.
    auto long_version = answer(file("yes"));
    long_version.version = std::string(200, 'x');
    assert(fetch(long_version, version, plan).error == ESP_OK && !version[0]);
    assert(plan.days[0].slots[47] == Slot::scheduled_on);
    // "Not changed" makes no sense when no version was asked for.
    assert(fetch(same, version, plan).error != ESP_OK);
}

void failed(const Server& next, bool cancelled = false) {
    OutagePlan plan{};
    plan.count = 1;
    plan.days[0].midnight = midnight;
    FileVersion version{'o', 'l', 'd'};
    assert(fetch(next, version, plan, cancelled).error != ESP_OK);
    assert(plan.count == 1 && plan.days[0].midnight == midnight);
    assert(std::string(version.data()) == "old");
}

void failures() {
    const auto good = answer(file());
    auto bad = good;
    bad.status = 404;
    failed(bad);
    bad = good;
    bad.status = 302;  // a redirect is not followed
    failed(bad);
    bad = good;
    bad.open = ESP_FAIL;
    failed(bad);
    bad = good;
    bad.headers = false;
    failed(bad);
    bad = good;
    bad.read_fails = true;
    failed(bad);
    bad = good;
    bad.complete = false;  // the connection was lost
    failed(bad);
    bad = good;
    bad.read_time_us = 31000000;  // too slow
    failed(bad);
    failed(good, true);
    failed(answer(file().substr(0, 200)));
    failed(answer("<html></html>"));
    failed(answer(file() + "}"));
    failed(answer(std::string(1024 * 1024 + 1, ' ')));  // too big
}

void cleanup_failure() {
    OutagePlan plan{};
    FileVersion version{};
    auto stuck = answer(file());
    stuck.cleanup = false;
    assert(!fetch(stuck, version, plan).cleanup_ok);
}
}  // namespace

int main() {
    updates();
    failures();
    cleanup_failure();
    std::puts("Outage schedule download: PASS (HTTPS settings, unchanged file, failures keep the old schedule)");
}
