#include "shelly_transport.hpp"
#include "esp_http_client.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <string>

enum class Scenario { good, bad, redirect, auth, oversized, truncated,
                      chunked, late, lost, cleanup, init_failure, open_failure };
struct MockClient {};
static MockClient client;
static Scenario scenario;
static std::int64_t micros;
static std::string body;
static std::size_t offset;
static int inits, closes;
static bool online;
static std::atomic_bool cancel{false};
static constexpr powerwatch::IPv4 target{192,168,1,10};

namespace powerwatch {
bool station_local_target(const IPv4& ip) { return online && ip == target; }
}
std::int64_t esp_timer_get_time() { return micros; }

esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* c) {
    ++inits;
    assert(std::strcmp(c->url, "http://192.168.1.10/rpc/EM.GetStatus?id=0") == 0);
    assert(c->method == HTTP_METHOD_GET && c->transport_type == HTTP_TRANSPORT_OVER_TCP);
    assert(c->disable_auto_redirect && c->max_authorization_retries == -1);
    assert(c->timeout_ms == 1000);
    return scenario == Scenario::init_failure ? nullptr : &client;
}
esp_err_t esp_http_client_open(esp_http_client_handle_t, int size) {
    assert(size == 0);
    return scenario == Scenario::open_failure ? ESP_FAIL : ESP_OK;
}
std::int64_t esp_http_client_fetch_headers(esp_http_client_handle_t) {
    return scenario == Scenario::oversized ? 4097 : body.size();
}
int esp_http_client_get_status_code(esp_http_client_handle_t) {
    if (scenario == Scenario::redirect) return 302;
    if (scenario == Scenario::auth) return 401;
    return 200;
}
bool esp_http_client_is_chunked_response(esp_http_client_handle_t) {
    return scenario == Scenario::chunked;
}
int esp_http_client_read(esp_http_client_handle_t, char* out, int len) {
    if (scenario == Scenario::truncated) return 0;
    if (scenario == Scenario::late) micros += 3000001;
    if (scenario == Scenario::lost) online = false;
    const auto n = std::min({static_cast<std::size_t>(len), body.size()-offset, 8UL});
    std::memcpy(out, body.data()+offset, n);
    offset += n;
    return static_cast<int>(n);
}
bool esp_http_client_is_complete_data_received(esp_http_client_handle_t) {
    return offset == body.size();
}
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t) {
    ++closes;
    return scenario == Scenario::cleanup ? ESP_FAIL : ESP_OK;
}

static void reset(Scenario s) {
    scenario = s; micros = 1000000; offset = 0; inits = closes = 0;
    online = true; cancel.store(false);
    body = s == Scenario::bad ? "not JSON" :
        R"({"id":0,"a_voltage":230,"b_voltage":231,"c_voltage":229})";
}

int main() {
    using namespace powerwatch;
    reset(Scenario::good);
    assert(read_shelly(target, false, cancel).error == ESP_ERR_INVALID_STATE);
    assert(read_shelly({8,8,8,8}, true, cancel).error == ESP_ERR_INVALID_STATE);
    assert(inits == 0);
    cancel.store(true);
    assert(read_shelly(target, true, cancel).error == ESP_ERR_INVALID_STATE);
    assert(inits == 0);
    reset(Scenario::good);
    const auto ok = read_shelly(target, true, cancel);
    assert(ok.error == ESP_OK && ok.cleanup_ok && closes == 1);
    assert(ok.reading.observation.observed_ms == 1000);
    assert(classify(ok.reading.observation, 1000, 15000, 30) == MainsState::present);
    for (auto s : {Scenario::bad, Scenario::redirect, Scenario::auth,
                   Scenario::oversized, Scenario::truncated, Scenario::chunked,
                   Scenario::late, Scenario::lost, Scenario::cleanup,
                   Scenario::open_failure, Scenario::init_failure}) {
        reset(s);
        auto result = read_shelly(target, true, cancel);
        assert(result.error != ESP_OK && !result.reading.observation.received);
        assert(result.cleanup_ok == (s != Scenario::cleanup));
        assert(closes == (s == Scenario::init_failure ? 0 : 1));
    }
    std::puts("Shelly read-only transport mocked SDK: PASS (12 scenario groups)");
}
