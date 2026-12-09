#include "telegram_runtime.hpp"
#include "telegram_profile_fixture.hpp"
#include "telegram_worker.hpp"
#include "outbound_lease.hpp"
#include "shelly_worker.hpp"
#include "ping_worker.hpp"
#include "freertos/task.h"
#include <memory>
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string_view>
using namespace powerwatch;

struct MockClient {};
namespace {
constexpr IPv4 ip{192,168,1,10};
constexpr std::string_view me=R"({"ok":true,"result":{"id":1,"is_bot":true,"first_name":"Fixture"}})";
constexpr std::string_view member=R"({"ok":true,"result":{"status":"administrator","user":{"id":1,"is_bot":true},"can_post_messages":true,"can_edit_messages":true}})";
constexpr std::string_view accepted=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
constexpr std::string_view limited=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
struct Reply { std::string_view method,body; int status=200; bool complete=true; };
std::array<Reply,6> script{};
unsigned count=0,calls=0,writes=0,commits=0;
bool worker_notice_mode=false, worker_meter_missing=false;
bool rebaseline_mode=false;
unsigned pair_reads=0;
constexpr IPv4 reference{192,168,1,1};
std::size_t offset=0;
std::int64_t clock_us=0;
bool gate=true,fail_commit=false,fail_cleanup=false;
DeliveryRecord disk{}, staged{};
bool profile_available=true;
unsigned profile_reads=0;
MockClient client;
esp_http_client_config_t config{};
const std::atomic_bool cancel{false};
bool live(void*) { return gate; }
DeliveryState state() {
    DeliveryState s{};
    assert(decode_delivery(disk,s));
    return s;
}
void reset(std::uint32_t cooldown=0,bool pending=false) {
    count=calls=writes=commits=0; offset=0; clock_us=0;
    gate=true; fail_commit=fail_cleanup=false; rebaseline_mode=false;
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1;
    s.cooldown_seconds=cooldown;
    if(pending) { s.pending=MessageIntent::create; s.pending_sequence=1; s.attempt=1; }
    assert(encode_delivery(s,disk));
}
BoundMeasurement sample() {
    const auto now=static_cast<std::uint64_t>(clock_us/1000);
    BoundMeasurement m{ip,{}};
    m.snapshot.observation={{{{230,true},{230,true},{230,true}}},now,true};
    m.snapshot.published_ms=now; m.snapshot.state=MainsState::present;
    m.snapshot.last_event={{SupplyChange::baseline,MainsState::unknown,
                            MainsState::present,now,false},1};
    return m;
}
ChainResult tick(TelegramRuntime& runtime) {
    return runtime.step(sample(),live,nullptr,cancel);
}
void setup_script(Reply third={"sendMessage",accepted}) {
    script={Reply{"getMe",me},Reply{"getChatMember",member},third,Reply{}};
    count=3;
}
}
esp_err_t nvs_open(const char* ns,nvs_open_mode_t,nvs_handle_t* h) {
    assert(std::strcmp(ns,"pw_telegram")==0); *h=1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t,const char* key,void* out,std::size_t* size) {
    if (std::strcmp(key,"profile")==0) {
        ++profile_reads;
        assert(out && *size==telegram_fixture.size());
        if (!profile_available) return ESP_ERR_NVS_NOT_FOUND;
        std::memcpy(out,telegram_fixture.data(),telegram_fixture.size());
        return ESP_OK;
    }
    assert(std::strcmp(key,"delivery_v1")==0 && out && *size==disk.size());
    std::memcpy(out,disk.data(),disk.size()); return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t,const char* key,const void* in,std::size_t size) {
    assert(std::strcmp(key,"delivery_v1")==0 && size==disk.size());
    ++writes; std::memcpy(staged.data(),in,size); return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) {
    ++commits;
    if(fail_commit) return ESP_FAIL;
    disk=staged; return ESP_OK;
}
void nvs_close(nvs_handle_t) {}
std::int64_t esp_timer_get_time() { return clock_us; }
esp_err_t esp_crt_bundle_attach(void*) { return ESP_OK; }
esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* cfg) {
    assert(calls<count);
    config=*cfg; offset=0;
    const auto method=script[calls].method;
    constexpr std::string_view prefix="https://api.telegram.org/bot1:fixture/";
    const std::string_view url=cfg->url;
    assert(url.substr(0,prefix.size())==prefix && url.substr(prefix.size())==method);
    assert(cfg->crt_bundle_attach && !cfg->skip_cert_common_name_check &&
           cfg->disable_auto_redirect && cfg->method==HTTP_METHOD_POST);
    return &client;
}
esp_err_t esp_http_client_set_header(esp_http_client_handle_t,const char*,const char*) { return ESP_OK; }
esp_err_t esp_http_client_open(esp_http_client_handle_t,int n) { assert(n>0); return ESP_OK; }
int esp_http_client_write(esp_http_client_handle_t,const char* data,int n) {
    const auto method=script[calls].method;
    const std::string_view body(data,n);
    if(method=="getMe") assert(body=="{}" && state().pending==MessageIntent::none);
    else if(method=="getChatMember") {
        assert(body=="{\"chat_id\":-123,\"user_id\":1}");
        assert(state().pending==MessageIntent::none);
    } else if(method=="editMessageText") {
        assert(state().pending==MessageIntent::edit && state().message_id==10);
        if(rebaseline_mode) {
            assert(calls>=3 && calls<=5 && commits==2*calls-3);
            assert(state().acknowledged==2 && state().pending_sequence==3);
            assert(body.find("Є світло")!=body.npos);
            assert(body.find("L1: 230.0")!=body.npos);
            assert(body.find("Світла немає")==body.npos);
        } else if(worker_notice_mode) {
            assert(calls==3 && commits==3 && body.find("Лічильник недоступний")!=body.npos);
            assert(body.find("0.0 В")==body.npos);
        } else if(calls==4) {
            assert(commits==5 && body.find("Світла немає")!=body.npos);
            assert(body.find("L1: 0.0")!=body.npos);
        } else {
            assert(commits==3 && body.find("L1: 231.0")!=body.npos);
        }
        assert(body.find("\"message_id\":10")!=body.npos);
    } else {
        assert(method=="sendMessage" && state().pending==MessageIntent::create);
        assert(commits==(calls==5?7U:1U) && body.find("L1: 230.0")!=body.npos);
    }
    return n;
}
std::int64_t esp_http_client_fetch_headers(esp_http_client_handle_t) {
    esp_http_client_event_t event{};
    event.event_id=HTTP_EVENT_ON_HEADER; event.user_data=config.user_data;
    char key[]="Content-Length", value[24]{};
    const auto size=script[calls].body.size();
    std::snprintf(value,sizeof(value),"%zu",size);
    event.header_key=key; event.header_value=value;
    assert(config.event_handler(&event)==ESP_OK);
    return static_cast<std::int64_t>(size);
}
int esp_http_client_get_status_code(esp_http_client_handle_t) { return script[calls].status; }
bool esp_http_client_is_chunked_response(esp_http_client_handle_t) { return false; }
int esp_http_client_read(esp_http_client_handle_t,char* data,int n) {
    const auto body=script[calls].body.substr(offset);
    const auto amount=body.size()<static_cast<std::size_t>(n)?body.size():static_cast<std::size_t>(n);
    std::memcpy(data,body.data(),amount); offset+=amount;
    return static_cast<int>(amount);
}
bool esp_http_client_is_complete_data_received(esp_http_client_handle_t) {
    return script[calls].complete;
}
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t) { ++calls; return fail_cleanup?ESP_FAIL:ESP_OK; }

void normal(const TelegramProfile& profile) {
    reset(60); setup_script();
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    assert(tick(runtime)==ChainResult::cooldown && !calls && !writes);
    clock_us=60000000;
    gate=false;
    assert(tick(runtime)==ChainResult::idle && !calls);
    gate=true;
    assert(tick(runtime)==ChainResult::idle && calls==2 && !writes);
    assert(tick(runtime)==ChainResult::delivered && calls==3 && commits==2);
    assert(state().message_id==10 && state().pending==MessageIntent::none);
    clock_us=120000000;
    assert(tick(runtime)==ChainResult::idle && calls==3 && commits==2);
}
// No history, report renderer, SD adapter or filesystem participates.
void cardless_cycle(const TelegramProfile& profile) {
    reset();
    script={Reply{"getMe",me},Reply{"getChatMember",member},
        Reply{"sendMessage",accepted},Reply{"editMessageText",accepted},
        Reply{"editMessageText",accepted},
        Reply{"sendMessage",R"({"ok":true,"result":{"message_id":11,"chat":{"id":-123}}})"}};
    count=6;
    TelegramRuntime runtime(true);
    assert(runtime.prepare_profile(profile,1,true,0));
    assert(tick(runtime)==ChainResult::idle && calls==2);
    assert(runtime.step({},live,nullptr,cancel)==ChainResult::idle && calls==2);
    assert(tick(runtime)==ChainResult::delivered && calls==3 && commits==2);
    clock_us=60000000;
    assert(tick(runtime)==ChainResult::idle && calls==3);
    auto changed=sample();
    changed.snapshot.observation.phases[0].volts=231;
    assert(runtime.step(changed,live,nullptr,cancel)==ChainResult::delivered);
    assert(calls==4 && commits==4 && state().message_id==10);
    clock_us=61000000;
    auto absent=sample();
    absent.snapshot.observation.phases={{{0,true},{0,true},{0,true}}};
    absent.snapshot.state=MainsState::absent;
    absent.snapshot.last_event={{SupplyChange::transition,MainsState::present,
                                  MainsState::absent,61000,false},2};
    assert(runtime.step(absent,live,nullptr,cancel)==ChainResult::idle);
    assert(calls==4 && commits==4);
    clock_us=120000000;
    absent.snapshot.observation.observed_ms=120000;
    absent.snapshot.published_ms=120000;
    assert(runtime.step(absent,live,nullptr,cancel)==ChainResult::delivered);
    assert(calls==5 && commits==6 && state().message_id==10);
    assert(runtime.step(absent,live,nullptr,cancel)==ChainResult::idle);
    clock_us=180000000;
    auto restored=sample();
    restored.snapshot.last_event={{SupplyChange::transition,MainsState::absent,
                                    MainsState::present,180000,false},3};
    assert(runtime.step(restored,live,nullptr,cancel)==ChainResult::delivered);
    assert(calls==6 && commits==8 && state().message_id==11);
    assert(state().pending==MessageIntent::none);
    assert(runtime.step(restored,live,nullptr,cancel)==ChainResult::idle && calls==6);
}
BoundMeasurement gap_sample() {
    BoundMeasurement m{ip,{}};
    m.snapshot.published_ms=10000;
    m.snapshot.last_event={{SupplyChange::unknown,MainsState::present,
                            MainsState::unknown,10000,true},2};
    return m;
}
BoundMeasurement baseline_sample() {
    auto m=sample();
    m.snapshot.last_event={{SupplyChange::baseline,MainsState::unknown,
                            MainsState::present,30000,true},3};
    return m;
}
void rebaseline_prepare(TelegramRuntime& runtime,const TelegramProfile& profile) {
    assert(runtime.prepare_profile(profile,1,true,0));
    assert(tick(runtime)==ChainResult::idle && calls==2);
    assert(tick(runtime)==ChainResult::delivered && calls==3 && commits==2);
    clock_us=10000000;
    assert(runtime.step(gap_sample(),live,nullptr,cancel)==ChainResult::idle);
    clock_us=30000000;
    assert(runtime.step(baseline_sample(),live,nullptr,cancel)==ChainResult::idle);
    assert(calls==3 && commits==2 && state().acknowledged==1);
}
void rebaseline_runtime(const TelegramProfile& profile) {
    for (unsigned terminal=0;terminal<2;++terminal) {
        reset(); rebaseline_mode=true;
        setup_script();
        script[3]={"editMessageText",limited,429};
        script[4]={"editMessageText",limited,429};
        script[5]=terminal?Reply{"editMessageText",limited,429}:
                           Reply{"editMessageText",accepted};
        count=6;
        TelegramRuntime runtime(true);
        rebaseline_prepare(runtime,profile);
        for (unsigned attempt=0;attempt<3;++attempt) {
            clock_us=(60000LL+120000LL*attempt)*1000-1000;
            assert(runtime.step(baseline_sample(),live,nullptr,cancel)==ChainResult::idle);
            assert(calls==3+attempt);
            clock_us+=1000;
            const auto expected=attempt<2?ChainResult::cooldown:
                terminal?ChainResult::locked:ChainResult::delivered;
            assert(runtime.step(baseline_sample(),live,nullptr,cancel)==expected);
            assert(calls==4+attempt && commits==4+2*attempt);
            assert(state().pending==MessageIntent::none && state().message_id==10);
            assert(state().acknowledged==(attempt==2 && !terminal?3U:2U));
            assert(state().rate_failures==(attempt==2 && !terminal?0U:attempt+1));
        }
        assert(runtime.step(baseline_sample(),live,nullptr,cancel)==
               (terminal?ChainResult::locked:ChainResult::idle));
        assert(calls==6 && commits==8);
    }
}
void rebaseline_faults(const TelegramProfile& profile) {
    for(unsigned fault=0;fault<3;++fault) {
        reset(); rebaseline_mode=true; setup_script();
        script[3]=fault==1?Reply{"editMessageText",accepted,200,false}:
            Reply{"editMessageText",R"({"ok":true,"result":{"message_id":11,"chat":{"id":-123}}})"};
        count=4;
        TelegramRuntime runtime(true);
        rebaseline_prepare(runtime,profile);
        clock_us=60000000; fail_commit=fault==0;
        assert(runtime.step(baseline_sample(),live,nullptr,cancel)==ChainResult::locked);
        assert(calls==(fault==0?3U:4U));
        assert(state().acknowledged==(fault==0?1U:2U) && state().message_id==10);
        assert(state().pending==(fault==0?MessageIntent::none:MessageIntent::edit));
        assert(runtime.step(baseline_sample(),live,nullptr,cancel)==ChainResult::locked);
        assert(calls==(fault==0?3U:4U));
    }
}
// Destroy and reconstruct the actual runtime over the same mocked NVS blob.
void rebaseline_restart(const TelegramProfile& profile) {
    for (unsigned fault=0;fault<3;++fault) {
        reset(); rebaseline_mode=true; setup_script();
        script[3]=fault==0?Reply{"editMessageText",accepted,200,false}:
                           Reply{"editMessageText",limited,429};
        count=4;
        {
            TelegramRuntime runtime(true);
            rebaseline_prepare(runtime,profile);
            clock_us=60000000;
            assert(runtime.step(baseline_sample(),live,nullptr,cancel)==
                   (fault==0?ChainResult::locked:ChainResult::cooldown));
        }
        assert(calls==4 && state().message_id==10 && state().acknowledged==2);
        assert(state().pending==(fault==0?MessageIntent::edit:MessageIntent::none));
        const auto before=disk;
        const auto before_writes=writes;
        // New boot identity is never implicitly rebound. An uncertain pending
        // edit cannot be reopened even with the original identity.
        {
            TelegramRuntime refused(true);
            assert(!refused.prepare_profile(profile,fault==0?1:2,true,0));
            assert(calls==4 && writes==before_writes && disk==before);
        }
        if (fault==0) continue;
        clock_us=0; calls=0; setup_script(); count=2;
        TelegramRuntime recovered(true);
        assert(recovered.prepare_profile(profile,1,true,0));
        clock_us=119999000;
        assert(recovered.step(baseline_sample(),live,nullptr,cancel)==ChainResult::cooldown);
        assert(!calls && writes==before_writes && disk==before);
        clock_us=120000000;
        assert(recovered.step(baseline_sample(),live,nullptr,cancel)==ChainResult::idle);
        assert(calls==2 && writes==before_writes && disk==before);
        if (fault==2) {
            auto replay=gap_sample();
            replay.snapshot.published_ms=120000;
            assert(recovered.step(replay,live,nullptr,cancel)==ChainResult::idle);
        }
        assert(recovered.step(baseline_sample(),live,nullptr,cancel)==ChainResult::locked);
        assert(calls==2 && writes==before_writes && disk==before);
    }
}
void startup_faults(const TelegramProfile& profile) {
    for(unsigned fault=0;fault<4;++fault) {
        reset(0,fault==0); setup_script();
        if(fault==2) script[0]={"getMe",limited,429};
        if(fault==3) script[1]={"getChatMember",me};
        TelegramRuntime runtime(true);
        const bool ok=runtime.prepare_profile(profile,fault==1?2:1,true,0);
        assert(ok==(fault>=2));
        if(!ok) assert(!calls && !writes);
        else {
            assert(tick(runtime)==ChainResult::locked);
            assert(calls==(fault==2?1:2));
            assert(tick(runtime)==ChainResult::locked);
            if(fault==2) assert(state().cooldown_seconds==120 && state().rate_failures==1 && commits==1);
            else assert(!writes);
        }
    }
}
void delivery_faults(const TelegramProfile& profile) {
    for(unsigned fault=0;fault<3;++fault) {
        reset(); setup_script({"sendMessage",accepted,200,false});
        TelegramRuntime runtime(true);
        assert(runtime.prepare_profile(profile,1,true,0));
        assert(tick(runtime)==ChainResult::idle && calls==2);
        fail_commit=fault==0; fail_cleanup=fault==2;
        assert(tick(runtime)==ChainResult::locked && calls==(fault==0?2:3));
        assert(tick(runtime)==ChainResult::locked);
        assert(runtime.transport_cleanup_ok()==(fault!=2));
        if(fault) assert(state().pending==MessageIntent::create);
    }
}
namespace {
void (*worker_entry)(void*)=nullptr;
unsigned worker_starts=0,worker_ticks=0;
bool worker_create=true,worker_deleted=false,worker_qualified=false;
bool worker_network=false,worker_clock=false,worker_bound=false;
bool worker_cleanup_fault=false;
bool worker_gap_mode=false,worker_gap_missed=false;
unsigned worker_measurement_stage=0;
std::uint64_t worker_initial_ms=0;
std::unique_ptr<OutboundArbiter::Lease> external_lease;
bool qualified_gate() { return worker_qualified; }

void worker_wait(unsigned tick) {
    assert(telegram_worker_phase()==TelegramPhase::waiting);
    assert(!profile_reads && !calls && !commits);
    if (tick==1) worker_qualified=true;
    if (tick==2) worker_network=true;
    if (tick==3) worker_clock=true;
    if (tick==4) worker_bound=true;
}

void worker_gap_tick(unsigned tick) {
    assert(profile_reads==1 && !pair_reads);
    if (tick==9) {
        assert(calls==3 && commits==2 && state().acknowledged==1);
        worker_initial_ms=static_cast<std::uint64_t>(clock_us/1000);
        worker_network=false;
        worker_measurement_stage=1;
        clock_us=9750000;
    } else if (tick==10) {
        assert(calls==3 && commits==2 && state().acknowledged==1);
        worker_network=true;
        if (worker_gap_missed) {
            external_lease=std::make_unique<OutboundArbiter::Lease>(outbound_https);
            assert(*external_lease);
        }
    } else if (tick==11) {
        assert(calls==3 && commits==2 && state().acknowledged==1);
        external_lease.reset();
        worker_measurement_stage=2;
        clock_us=static_cast<std::int64_t>(worker_initial_ms+60000)*1000-250000;
    } else if (tick==12 || tick==13) {
        assert(!worker_gap_missed && calls==4 && commits==4);
        assert(state().acknowledged==3 && state().message_id==10);
        assert(state().pending==MessageIntent::none);
        if (tick==13) request_telegram_stop();
    } else assert(false);
}

void worker_run_tick(unsigned tick) {
    assert(telegram_worker_phase()==TelegramPhase::running);
    assert(profile_reads==1);
    if (worker_gap_mode && tick>=9) { worker_gap_tick(tick); return; }
    if (tick==5) {
        assert(!calls && !commits);
        external_lease=std::make_unique<OutboundArbiter::Lease>(outbound_https);
        assert(*external_lease);
    } else if (tick==6) {
        assert(!calls && !commits);
        external_lease.reset();
    } else if (tick==7) {
        assert(calls==2 && !commits);
        worker_network=false;
    } else if (tick==8) {
        assert(calls==2 && !commits);
        worker_network=true;
        fail_cleanup=worker_cleanup_fault;
    } else if (tick==9) {
        assert(!worker_cleanup_fault && calls==3 && commits==2);
        assert(state().message_id==10 && state().pending==MessageIntent::none);
        if (worker_notice_mode) {
            worker_meter_missing=true;
            clock_us+=60000000;
        } else request_telegram_stop();
    } else if (tick==10 && worker_notice_mode) {
        assert(calls==4 && commits==4 && state().message_id==10);
        assert(state().acknowledged==1 && state().pending==MessageIntent::none);
        assert(pair_reads>0);
        request_telegram_stop();
    } else {
        assert(false);
    }
}

void worker_fixture(std::string_view mode) {
    reset();
    setup_script();
    worker_notice_mode=mode=="--worker-notice";
    worker_gap_mode=mode=="--worker-gap-observed" || mode=="--worker-gap-missed";
    worker_gap_missed=mode=="--worker-gap-missed";
    rebaseline_mode=worker_gap_mode;
    if(worker_notice_mode || (worker_gap_mode && !worker_gap_missed)) {
        script[3]={"editMessageText",accepted}; count=4;
    }
    assert(telegram_worker_phase()==TelegramPhase::disabled);
    assert(start_telegram_worker(ip,1,false,qualified_gate)==ESP_ERR_INVALID_STATE);
    assert(start_telegram_worker(ip,0,true,qualified_gate)==ESP_ERR_INVALID_ARG);
    assert(start_telegram_worker(ip,1,true,nullptr)==ESP_ERR_INVALID_ARG);
    assert(start_telegram_worker({8,8,8,8},1,true,qualified_gate)==ESP_ERR_INVALID_ARG);
    assert(!worker_starts);
    worker_create=mode!="--worker-start-failure";
    worker_cleanup_fault=mode=="--worker-cleanup-fault";
    profile_available=mode!="--worker-profile-fault";
    HybridProfile diagnostic{};
    diagnostic.enabled=true; diagnostic.meter=ip; diagnostic.reference=reference;
    constexpr std::string_view uuid="01234567-89ab-cdef-0123-456789abcdef";
    for (std::size_t i=0;i<uuid.size();++i) diagnostic.uuid[i]=uuid[i];
    auto wrong=diagnostic; wrong.meter={192,168,1,20};
    assert(start_telegram_worker(ip,1,true,qualified_gate,&wrong)==ESP_ERR_INVALID_ARG);
    assert(!worker_starts);
    const auto result=start_telegram_worker(ip,1,true,qualified_gate,
                                            worker_notice_mode?&diagnostic:nullptr);
    diagnostic={}; // The worker must own a copy.
    assert(worker_starts==1);
    assert(start_telegram_worker(ip,1,true,qualified_gate)==ESP_ERR_INVALID_STATE);
    if (!worker_create) {
        assert(result==ESP_ERR_NO_MEM && !worker_entry);
        assert(telegram_worker_phase()==TelegramPhase::locked);
    } else {
        assert(result==ESP_OK && worker_entry);
        worker_entry(nullptr);
        assert(worker_deleted);
        if (!profile_available) {
            assert(worker_ticks==4 && profile_reads==1 && !calls && !commits);
            assert(telegram_worker_phase()==TelegramPhase::locked);
        } else if (worker_cleanup_fault) {
            assert(worker_ticks==8 && calls==3 && commits==1);
            assert(state().pending==MessageIntent::create && outbound_https.locked());
            assert(telegram_worker_phase()==TelegramPhase::locked);
        } else if (worker_gap_mode) {
            assert(worker_ticks==(worker_gap_missed?11U:13U));
            assert(calls==(worker_gap_missed?3U:4U));
            assert(commits==(worker_gap_missed?2U:4U));
            assert(state().acknowledged==(worker_gap_missed?1U:3U));
            assert(state().message_id==10 && state().pending==MessageIntent::none);
            assert(telegram_worker_phase()==(worker_gap_missed?
                TelegramPhase::locked:TelegramPhase::stopped));
            assert(!outbound_https.locked() && !pair_reads);
        } else {
            assert(worker_ticks==(worker_notice_mode?10U:9U) &&
                   calls==(worker_notice_mode?4U:3U) && commits==(worker_notice_mode?4U:2U));
            if (!worker_notice_mode) assert(pair_reads==0);
            assert(telegram_worker_phase()==TelegramPhase::stopped);
            assert(!outbound_https.locked());
        }
    }
    assert(start_telegram_worker(ip,1,true,qualified_gate)==ESP_ERR_INVALID_STATE);
    std::printf("Telegram worker fixture %.*s: PASS\n",int(mode.size()),mode.data());
}
}

int xTaskCreate(void (*fn)(void*),const char* name,unsigned stack,void* arg,
                unsigned priority,TaskHandle_t* out) {
    assert(std::string_view(name)=="pw_telegram" && stack==12288 &&
           !arg && priority==3 && !out);
    ++worker_starts;
    if (!worker_create) return 0;
    worker_entry=fn;
    return pdPASS;
}
void vTaskDelay(unsigned ticks) {
    assert(ticks==250 && ++worker_ticks<=(worker_gap_mode?13U:10U));
    if (worker_ticks<=4) worker_wait(worker_ticks);
    else worker_run_tick(worker_ticks);
    clock_us+=250000;
}
void vTaskDelete(TaskHandle_t handle) {
    assert(!handle && !worker_deleted);
    worker_deleted=true;
}
namespace powerwatch {
bool station_ready() { return worker_network; }
bool station_local_target(const IPv4& target) {
    return worker_network && (target==ip || (worker_notice_mode && target==reference));
}
bool clock_plausible() { return worker_clock; }
BoundMeasurement bound_shelly_snapshot() {
    auto value=worker_meter_missing?BoundMeasurement{ip,{}}:sample();
    if (worker_gap_mode && worker_measurement_stage==1) value=gap_sample();
    if (worker_gap_mode && worker_measurement_stage==2) value=baseline_sample();
    if (!worker_bound) value.target={};
    return value;
}
PairedPingSnapshot paired_ping_snapshot() {
    ++pair_reads;
    return {ip,reference,PingState::unreachable,PingState::reachable,
            static_cast<std::uint64_t>(clock_us/1000),false};
}
}
int main(int argc,char** argv) {
    if (argc==2) {
        const std::string_view mode=argv[1];
        assert(mode=="--worker-normal" || mode=="--worker-start-failure" ||
               mode=="--worker-cleanup-fault" || mode=="--worker-profile-fault" ||
               mode=="--worker-notice" || mode=="--worker-gap-observed" ||
               mode=="--worker-gap-missed");
        worker_fixture(mode);
        return 0;
    }
    assert(argc==1);
    TelegramProfile p;
    assert(decode_telegram_profile(telegram_fixture,p));
    normal(p); startup_faults(p); delivery_faults(p); cardless_cycle(p);
    rebaseline_runtime(p); rebaseline_faults(p); rebaseline_restart(p);
    std::puts("Observed-gap runtime restart: PASS (pending, boot scope, persisted cooldown, replay denial)");
    std::puts("Observed-gap SDK delivery: PASS (NVS, repeated 429, terminal faults)");
    std::puts("Cardless current-voltage cycle: PASS (create, edit, outage, restore, dedup)");
    std::puts("Telegram runtime end-to-end mock: PASS (cooldown, ordered preflight, committed POST, failures)");
}
