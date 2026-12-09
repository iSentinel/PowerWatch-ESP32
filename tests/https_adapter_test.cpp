#include "https_transport.hpp"
#include "dispatch_transport.hpp"
#include "qualified_time.hpp"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_timer.h"
#include <cassert>
#include <cstdio>
#include <cstring>

enum class Scenario { good, redirect, oversized, pending, timeout,
                      malformed, rate_limit, init_fail, cleanup_fail,
                      cancel, incomplete, negative_start, rollback,
                      partial_rollback, deadline_boundary, cleanup_timeout,
                      cleanup_cancel, negative_data, null_data, late_data,
                      duplicate_finish, chunked, no_length, duplicate_length,
                      mixed_framing, invalid_length, short_body, long_body,
                      invalid_transfer, late_header, cleanup_header, empty_body,
                      silent_redirect };
struct MockClient { esp_http_client_config_t config; };
static MockClient client{};
static Scenario scenario{};
static int calls, inits, cleans;
static std::int64_t micros;
static std::atomic_bool cancel{false};

static void reset(Scenario value) {
    scenario = value;
    calls = inits = cleans = 0;
    micros = value==Scenario::negative_start?-1:0;
    cancel.store(false);
}

esp_err_t esp_crt_bundle_attach(void*) { return ESP_OK; }
std::int64_t esp_timer_get_time() { return micros; }
void vTaskDelay(int ms) { micros += ms * 1000; }

esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* cfg) {
    ++inits;
    assert(cfg->method == HTTP_METHOD_GET);
    assert(cfg->transport_type == HTTP_TRANSPORT_OVER_SSL);
    assert(cfg->crt_bundle_attach == esp_crt_bundle_attach);
    assert(!cfg->skip_cert_common_name_check && cfg->disable_auto_redirect);
    assert(cfg->max_authorization_retries == -1 && cfg->is_async);
    assert(cfg->timeout_ms == 1000 && cfg->buffer_size == 1024);
    client.config = *cfg;
    return scenario == Scenario::init_fail ? nullptr : &client;
}

static void emit(int id, const char* data = nullptr, int len = 0,
                 const char* key = nullptr, const char* value = nullptr) {
    esp_http_client_event_t e{id, client.config.user_data,
        const_cast<char*>(data), len, const_cast<char*>(key),
        const_cast<char*>(value)};
    // Deliberately ignore callback errors, as SDK parsers can do.
    client.config.event_handler(&e);
}

esp_err_t esp_http_client_perform(esp_http_client_handle_t c) {
    assert(c == &client);
    ++calls;
    if (scenario == Scenario::pending && calls == 1)
        return ESP_ERR_HTTP_EAGAIN;
    if (scenario == Scenario::partial_rollback) {
        if (calls==1) { micros=100000; return ESP_ERR_HTTP_EAGAIN; }
        micros=50000; // Still after request start, but before last observation.
    }
    if (scenario == Scenario::rollback) micros=-1;
    if (scenario == Scenario::deadline_boundary) micros=10000000;
    if (scenario == Scenario::timeout) {
        micros += 10000001;
        return ESP_OK;
    }
    if (scenario == Scenario::cancel) {
        cancel.store(true);
        return ESP_ERR_HTTP_EAGAIN;
    }
    if (scenario == Scenario::redirect) emit(HTTP_EVENT_REDIRECT);
    if (scenario == Scenario::rate_limit)
        emit(HTTP_EVENT_ON_HEADER, nullptr, 0, "retry-after", "120");
    if (scenario == Scenario::chunked || scenario == Scenario::mixed_framing ||
        scenario == Scenario::invalid_transfer)
        emit(HTTP_EVENT_ON_HEADER,nullptr,0,"Transfer-Encoding",
             scenario==Scenario::invalid_transfer?"gzip":"chunked");
    if (scenario != Scenario::chunked && scenario != Scenario::no_length &&
        scenario != Scenario::invalid_transfer && scenario != Scenario::empty_body) {
        const char* length=scenario==Scenario::short_body?"3":
            scenario==Scenario::long_body?"1":scenario==Scenario::invalid_length?"2,2":"2";
        if (scenario==Scenario::oversized) length="8192";
        emit(HTTP_EVENT_ON_HEADER,nullptr,0,"Content-Length",length);
    }
    if (scenario==Scenario::duplicate_length)
        emit(HTTP_EVENT_ON_HEADER,nullptr,0,"Content-Length","2");
    if (scenario == Scenario::oversized) {
        static char body[8193]{};
        emit(HTTP_EVENT_ON_DATA, body, sizeof(body));
    } else if (scenario == Scenario::malformed) {
        emit(HTTP_EVENT_ON_DATA, "NO", 2);
    } else if (scenario!=Scenario::empty_body) {
        emit(HTTP_EVENT_ON_DATA, "O", 1);
        emit(HTTP_EVENT_ON_DATA, "K", 1);
    }
    if (scenario==Scenario::late_header)
        emit(HTTP_EVENT_ON_HEADER,nullptr,0,"Content-Length","2");
    if (scenario == Scenario::negative_data) emit(HTTP_EVENT_ON_DATA,"O",-1);
    if (scenario == Scenario::null_data) emit(HTTP_EVENT_ON_DATA,nullptr,1);
    if (scenario != Scenario::incomplete) emit(HTTP_EVENT_ON_FINISH);
    if (scenario == Scenario::late_data) emit(HTTP_EVENT_ON_DATA,"",0);
    if (scenario == Scenario::duplicate_finish) emit(HTTP_EVENT_ON_FINISH);
    return ESP_OK;
}
int esp_http_client_get_status_code(esp_http_client_handle_t) {
    if (scenario == Scenario::rate_limit) return 429;
    if (scenario == Scenario::redirect || scenario==Scenario::silent_redirect) return 302;
    if (scenario == Scenario::empty_body) return 204;
    return 200;
}
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t c) {
    assert(c == &client);
    ++cleans;
    if (scenario == Scenario::cleanup_timeout) micros=10000000;
    if (scenario == Scenario::cleanup_cancel) cancel.store(true);
    if (scenario == Scenario::cleanup_header)
        emit(HTTP_EVENT_ON_HEADER,nullptr,0,"Content-Length","2");
    return scenario == Scenario::cleanup_fail ? ESP_FAIL : ESP_OK;
}

static powerwatch::HttpsResult run(Scenario value) {
    reset(value);
    return powerwatch::https_get("https://example.invalid/fixture",
                                 true, true, cancel);
}

static unsigned gate_calls=0, gate_budget=0;
static bool live_gate() { return ++gate_calls<=gate_budget; }

static void gate_tests() {
    using namespace powerwatch;
    // Revoked before initialization: no SDK operation.
    reset(Scenario::good); gate_calls=0; gate_budget=0;
    auto r=https_get("https://example.invalid/fixture",true,true,cancel,live_gate);
    assert(r.error==ESP_ERR_INVALID_STATE && r.cleanup_ok && inits==0);
    // Revoked after init, before first perform: cleanup only.
    reset(Scenario::good); gate_calls=0; gate_budget=1;
    r=https_get("https://example.invalid/fixture",true,true,cancel,live_gate);
    assert(r.error==ESP_ERR_TIMEOUT && r.cleanup_ok && inits==1 && calls==0 && cleans==1);
    // Revoked between two async performs: no second attempt.
    reset(Scenario::pending); gate_calls=0; gate_budget=3;
    r=https_get("https://example.invalid/fixture",true,true,cancel,live_gate);
    assert(r.error==ESP_ERR_TIMEOUT && r.cleanup_ok && calls==1 && cleans==1);
    // Revoked immediately after a complete response: do not accept success.
    reset(Scenario::good); gate_calls=0; gate_budget=2;
    r=https_get("https://example.invalid/fixture",true,true,cancel,live_gate);
    assert(r.error==ESP_ERR_TIMEOUT && r.cleanup_ok && calls==1 && cleans==1);
    reset(Scenario::good); gate_calls=0; gate_budget=3;
    r=https_get("https://example.invalid/fixture",true,true,cancel,live_gate);
    assert(r.error==ESP_ERR_TIMEOUT && r.cleanup_ok && calls==1 && cleans==1);
    assert(!r.body_exact_ok && !r.retry_after_ms);
    reset(Scenario::good); gate_calls=0; gate_budget=20;
    r=https_get("https://example.invalid/fixture",true,true,cancel,live_gate);
    assert(r.error==ESP_OK && r.cleanup_ok && r.body_exact_ok);
    std::puts("HTTPS live gate: PASS (before init/perform, pending, completed, admitted)");
}

namespace {
constexpr powerwatch::TimeAuthority authority{7,3};
constexpr std::int64_t epoch=1796083200;
powerwatch::QualifiedTime* time_owner=nullptr;
enum class TimeFault { none, revoke, revision, jump };
TimeFault time_fault=TimeFault::none;

powerwatch::TimeCheck time_check() {
    auto check=powerwatch::TimeCheck{
        authority,{epoch+micros/1000000,static_cast<std::uint64_t>(micros/1000)},true};
    if (calls && time_fault==TimeFault::revoke) check.authorized=false;
    if (calls && time_fault==TimeFault::revision) ++check.authority.revision;
    if (calls && time_fault==TimeFault::jump) check.local.epoch+=3;
    return check;
}
bool time_gate() {
    return time_owner && time_owner->trusted(time_check());
}
void qualified_time_dispatch() {
    using namespace powerwatch;
    for (auto fault:{TimeFault::none,TimeFault::revoke,TimeFault::revision,TimeFault::jump}) {
        reset(Scenario::pending);
        time_fault=fault;
        QualifiedTime owner(authority);
        time_owner=&owner;
        const auto check=time_check();
        assert(owner.observe({authority,1,check.local,500,true},check));
        const auto r=https_get("https://example.invalid/fixture",true,true,cancel,time_gate);
        assert(r.cleanup_ok && cleans==1);
        if (fault==TimeFault::none) assert(r.error==ESP_OK && calls==2);
        else {
            assert(r.error==ESP_ERR_TIMEOUT && calls==1);
            time_fault=TimeFault::none;
            assert(!time_gate()); // fresh evidence required, no automatic reopening
        }
        time_owner=nullptr;
    }
    reset(Scenario::pending);
    time_fault=TimeFault::none;
    QualifiedTime owner(authority);
    time_owner=&owner;
    const auto check=time_check();
    assert(owner.observe({authority,1,check.local,500,true},check));
    micros=299990000;
    const auto r=https_get("https://example.invalid/fixture",true,true,cancel,time_gate);
    assert(r.error==ESP_ERR_TIMEOUT && r.cleanup_ok && calls==1 && cleans==1);
    assert(!time_gate());
    reset(Scenario::good);
    time_owner=nullptr;
    assert(https_get("https://example.invalid/fixture",true,true,cancel,time_gate).error==
           ESP_ERR_INVALID_STATE && inits==0);
    std::puts("Qualified-time HTTPS integration: PASS (expiry, revocation, revision, drift, missing authority)");
}
}

static void deadline_and_callback_tests() {
    auto r=run(Scenario::negative_start);
    assert(r.error==ESP_ERR_INVALID_STATE && r.cleanup_ok && !inits && !calls);
    for (auto fault:{Scenario::rollback,Scenario::partial_rollback,
                     Scenario::deadline_boundary,Scenario::cleanup_timeout,
                     Scenario::cleanup_cancel}) {
        r=run(fault);
        assert(r.error==ESP_ERR_TIMEOUT && r.cleanup_ok && cleans==1);
        assert(!r.body_exact_ok && !r.retry_after_ms);
        assert(calls==(fault==Scenario::partial_rollback?2:1));
    }
    for (auto fault:{Scenario::negative_data,Scenario::null_data,
                     Scenario::late_data,Scenario::duplicate_finish}) {
        r=run(fault);
        assert(r.error==ESP_ERR_INVALID_RESPONSE && r.rejected && r.cleanup_ok);
        assert(!r.body_exact_ok && !r.retry_after_ms && calls==1 && cleans==1);
    }
    std::puts("HTTPS deadline and callback faults: PASS (10 cases, cleanup gate)");
}

static void framing_tests() {
    for (auto fault:{Scenario::no_length,Scenario::duplicate_length,
                     Scenario::mixed_framing,Scenario::invalid_length,
                     Scenario::short_body,Scenario::long_body,
                     Scenario::invalid_transfer,Scenario::late_header,
                     Scenario::cleanup_header,Scenario::silent_redirect}) {
        const auto r=run(fault);
        assert(r.error==ESP_ERR_INVALID_RESPONSE && r.rejected && r.cleanup_ok);
        assert(!r.body_exact_ok && !r.retry_after_ms && cleans==1 && calls==1);
    }
    auto r=run(Scenario::chunked);
    assert(r.error==ESP_OK && r.body_exact_ok && r.body_bytes==2);
    r=run(Scenario::empty_body);
    assert(r.error==ESP_OK && r.status==204 && !r.body_exact_ok && !r.body_bytes);
    std::puts("HTTPS GET explicit response framing: PASS (10 rejection cases, chunked and empty)");
}

int main() {
    framing_tests();
    deadline_and_callback_tests();
    gate_tests();
    qualified_time_dispatch();
    using powerwatch::https_get;
    reset(Scenario::good);
    assert(https_get("https://example.invalid", false, true, cancel).error
           == ESP_ERR_INVALID_STATE);
    assert(https_get("http://example.invalid", true, true, cancel).rejected);
    assert(inits == 0 && calls == 0 && cleans == 0);
    auto r = run(Scenario::good);
    assert(r.error == ESP_OK && r.body_exact_ok && r.body_bytes == 2);
    assert(cleans == 1 && r.cleanup_ok);
    r = run(Scenario::pending);
    assert(r.error == ESP_OK && calls == 2 && cleans == 1);
    r = run(Scenario::redirect);
    assert(r.rejected && r.error == ESP_ERR_INVALID_RESPONSE && cleans == 1);
    r = run(Scenario::oversized);
    assert(r.rejected && r.error == ESP_ERR_INVALID_RESPONSE && cleans == 1);
    r = run(Scenario::timeout);
    assert(r.error == ESP_ERR_TIMEOUT && cleans == 1);
    r = run(Scenario::cancel);
    assert(r.error == ESP_ERR_TIMEOUT && cleans == 1);
    r = run(Scenario::malformed);
    assert(r.error == ESP_OK && !r.body_exact_ok && cleans == 1);
    r = run(Scenario::rate_limit);
    assert(r.status == 429 && r.retry_after_ms == 120000 && cleans == 1);
    r = run(Scenario::init_fail);
    assert(r.error == ESP_ERR_NO_MEM && r.cleanup_ok && cleans == 0);
    r = run(Scenario::cleanup_fail);
    assert(!r.cleanup_ok && cleans == 1 && !r.body_exact_ok);
    r = run(Scenario::incomplete);
    assert(r.error == ESP_ERR_INVALID_RESPONSE && !r.body_exact_ok);
    std::puts("HTTPS adapter with mocked SDK: PASS (13 scenario groups)");

    using namespace powerwatch;
    DispatchController controller;
    DispatchSettings settings{};
    settings.healthchecks = true;
    settings.health = HealthSignal::healthy;
    settings.uuid = "01234567-89ab-cdef-0123-456789abcdef";
    assert(controller.configure(Service::healthchecks, true, 60000, 0));
    assert(controller.tick(settings, 59999, true, true).request.action ==
           RequestAction::none);
    auto command = controller.tick(settings, 60000, true, true);
    assert(command.request.service == Service::healthchecks);
    reset(Scenario::good);
    auto report = execute_dispatch(command, true, true, cancel);
    assert(report.transport_ok && report.cleanup_ok && report.exact_ok);
    assert(controller.finish(command.request.token, report, 60001));
    assert(controller.tick(settings, 120000, true, true).request.action ==
           RequestAction::none);
    command = controller.tick(settings, 120001, true, true);
    reset(Scenario::malformed);
    report = execute_dispatch(command, true, true, cancel);
    assert(report.transport_ok && !report.exact_ok);
    assert(controller.finish(command.request.token, report, 120002));
    assert(controller.tick(settings, 240002, true, true).request.action ==
           RequestAction::none);
    Dispatch blocked{};
    blocked.request = {RequestAction::start, Service::svitlobot, 1};
    reset(Scenario::good);
    report = execute_dispatch(blocked, true, true, cancel);
    assert(report.rejected && report.cleanup_ok && inits == 0);
    blocked.request.service = Service::custom_url;
    blocked.endpoint.fill('X');
    report = execute_dispatch(blocked, true, true, cancel);
    assert(report.rejected && inits == 0);
    std::puts("Dispatch-to-HTTPS mocked integration: PASS");
}
