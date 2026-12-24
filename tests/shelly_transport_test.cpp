#include "shelly_transport.hpp"
#include "esp_http_client.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <string>

enum class Scenario { good, bad, redirect, auth, oversized, truncated,
                      chunked, late, lost, cleanup, init_failure, open_failure, digest, bad_realm, duplicate, basic, second_401, unexpected_200,
                      reuse, stale };
struct MockClient { esp_http_client_config_t config{}; };
static MockClient client;
static Scenario scenario;
static std::int64_t micros;
static std::string body;
static std::size_t offset;
static int inits, closes;
static bool online;
static bool sent_auth;
static bool signed_now;  // the current request carries Authorization
static std::string last_auth;
static std::atomic_bool cancel{false};
static constexpr powerwatch::IPv4 target{192,168,1,10};

namespace powerwatch {
bool station_local_target(const IPv4& ip) { return online && ip == target; }
}
std::int64_t esp_timer_get_time() { return micros; }

esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* c) {
    ++inits;
    signed_now = false;
    client.config = *c;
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
esp_err_t esp_http_client_set_header(esp_http_client_handle_t, const char* key,
                                     const char* value) {
    assert(std::strcmp(key, "Authorization") == 0);
    assert(inits >= 1 && closes == inits - 1);  // set on the open request
    assert(std::string_view(value).find("algorithm=SHA-256") != std::string_view::npos);
    assert(std::string_view(value).find("fixture-pass") == std::string_view::npos);
    sent_auth = signed_now = true;
    last_auth = value;
    return ESP_OK;
}
static bool session_scenario() {
    return scenario == Scenario::reuse || scenario == Scenario::stale;
}
// Session scenarios: unsigned requests get a challenge; in "stale" the
// first signed request after a stored nonce is rejected with a new one.
static bool session_rejects() {
    if (!session_scenario()) return false;
    if (!signed_now) return true;
    return scenario == Scenario::stale && inits == 1;
}
static void send_challenge(const char* text) {
    esp_http_client_event_t event{HTTP_EVENT_ON_HEADER, client.config.user_data,
        nullptr, 0, const_cast<char*>("WWW-Authenticate"), const_cast<char*>(text)};
    client.config.event_handler(&event);
}
static bool challenge_scenario() {
    return scenario == Scenario::digest || scenario == Scenario::bad_realm ||
        scenario == Scenario::duplicate || scenario == Scenario::basic ||
        scenario == Scenario::second_401;
}
std::int64_t esp_http_client_fetch_headers(esp_http_client_handle_t) {
    if (session_rejects()) {
        send_challenge(scenario == Scenario::stale && signed_now ?
            "Digest qop=auth, realm=shellypro3em-fixture, nonce=fresh, algorithm=SHA-256" :
            "Digest qop=auth, realm=shellypro3em-fixture, nonce=abc, algorithm=SHA-256");
        return 0;
    }
    if (challenge_scenario() && inits == 1) {
        const char* text = scenario == Scenario::basic ? "Basic realm=wrong" :
            scenario == Scenario::bad_realm ?
            "Digest qop=auth, realm=wrong, nonce=abc, algorithm=SHA-256" :
            "Digest qop=auth, realm=shellypro3em-fixture, nonce=abc, algorithm=SHA-256";
        esp_http_client_event_t event{HTTP_EVENT_ON_HEADER, client.config.user_data,
            nullptr, 0, const_cast<char*>("WWW-Authenticate"), const_cast<char*>(text)};
        client.config.event_handler(&event);
        if (scenario == Scenario::duplicate) client.config.event_handler(&event);
        return 0;
    }
    return scenario == Scenario::oversized ? 4097 : body.size();
}
int esp_http_client_get_status_code(esp_http_client_handle_t) {
    if (scenario == Scenario::redirect) return 302;
    if (session_rejects()) return 401;
    if (scenario == Scenario::auth || (challenge_scenario() && inits == 1) ||
        scenario == Scenario::second_401) return 401;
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
    online = true; sent_auth = signed_now = false; last_auth.clear(); cancel.store(false);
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
    ShellyAuth auth{"shellypro3em-fixture", "fixture-pass", true};
    reset(Scenario::digest);
    auto secured = read_shelly(target, true, cancel, auth);
    assert(secured.error == ESP_OK && sent_auth && inits == 2 && closes == 2);
    for (auto failure : {Scenario::bad_realm, Scenario::duplicate, Scenario::basic,
                         Scenario::unexpected_200, Scenario::second_401}) {
        reset(failure);
        secured = read_shelly(target, true, cancel, auth);
        assert(secured.error != ESP_OK && !secured.reading.observation.received);
        assert(inits == (failure == Scenario::second_401 ? 2 : 1));
        assert(closes == inits);
        assert(sent_auth == (failure == Scenario::second_401));
    }
    // A session reuses the nonce: the second read is one signed request.
    DigestSession session;
    reset(Scenario::reuse);
    assert(read_shelly(target, true, cancel, auth, &session).error == ESP_OK);
    assert(inits == 2 && session.nonce_count == 1);
    assert(last_auth.find("nc=00000001") != std::string::npos);
    reset(Scenario::reuse);
    assert(read_shelly(target, true, cancel, auth, &session).error == ESP_OK);
    assert(inits == 1 && closes == 1 && session.nonce_count == 2);
    assert(last_auth.find("nc=00000002") != std::string::npos);
    assert(last_auth.find("nonce=\"abc\"") != std::string::npos);
    // An expired nonce: 401 with a fresh challenge, answered once (nc=1).
    reset(Scenario::stale);
    assert(read_shelly(target, true, cancel, auth, &session).error == ESP_OK);
    assert(inits == 2 && closes == 2 && session.nonce_count == 1);
    assert(last_auth.find("nonce=\"fresh\"") != std::string::npos);
    assert(last_auth.find("nc=00000001") != std::string::npos);
    // A failed signed read drops the session; the next read starts over.
    reset(Scenario::second_401);
    session.nonce_count = 5;
    assert(read_shelly(target, true, cancel, auth, &session).error != ESP_OK);
    assert(session.nonce_count == 0);
    std::puts("Shelly transport mocked SDK: PASS (12 LAN + 6 Digest + 4 session scenario groups)");
}
