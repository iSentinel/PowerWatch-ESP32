#include "telegram_worker.hpp"
#include "telegram_runtime.hpp"
#include "outbound_lease.hpp"
#include "wifi_station.hpp"
#include "clock_service.hpp"
#include "shelly_worker.hpp"
#include "ping_worker.hpp"
#include "hybrid_monitor.hpp"
#include "journal_nvs.hpp"
#include "outage_report.hpp"
#include "day_report.hpp"
#include "device_facts.hpp"
#include "voltage_alert.hpp"
#include "voltage_day.hpp"
#include "uptime.hpp"
#include <cmath>
#include <ctime>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

namespace powerwatch {
namespace {
std::atomic_bool reserved{false}, cancel{false};
std::atomic<TelegramPhase> phase{TelegramPhase::disabled};
std::atomic<std::uint64_t> progress_ms{0};  // last loop pass, for the supervisor
HybridConfig hybrid{};  // meter, reference and wiring flags
IPv4 meter{};
std::uint64_t boot=0;
// Lives for the whole boot, so the message sequence keeps counting when
// the bot starts again after a lock.
ChannelTracker tracker;
VoltageAlert voltage_alert;
// Used only by the Telegram task.
StoredJournal journal;
VoltageDay voltage_day;
VoltageWeek voltage_week;
VoltageEvents voltage_events;
std::int64_t sent_evening=0, sent_outage=0;  // see OnceMessage
TelegramQualifiedGate qualified=nullptr;
ScheduleSource schedule_source{};
BoardSettings firmware_settings{};  // without the changes from Telegram
SettingsEditor settings;
BoardSettings in_use{};  // settings.now() after the last change
// The two limits for other tasks in one number, in tenths of a volt: low in
// the upper half, high in the lower half. 0: Telegram has not started yet.
std::atomic<std::uint32_t> shared_limits{0};

constexpr char tag[]="pw_telegram";
// Bytes. Up to 9 KB are used by our own code at the start, and the rest is
// for the secure connection. /device shows how much was never used.
constexpr std::uint32_t stack_size=20480;

// Bind the stored delivery record to this boot before any delivery.
// A new device gets a fresh record; an existing one is moved to the new
// boot. Enabling Telegram in menuconfig is
// the owner's approval for both steps. An unfinished send from the last
// boot is closed during the move (see resolve_interrupted).
bool bind_delivery_to_boot(std::int64_t chat,std::uint64_t bot) {
    InitCommit created=InitCommit::denied;
    {
        DeliveryNvs store(true);
        created=store.initialize(boot,chat,bot,true,true);
    }
    if (created==InitCommit::committed) return true;
    if (created!=InitCommit::exists) {
        ESP_LOGE(tag,"delivery record: create failed (%d)",static_cast<int>(created));
        return false;
    }
    DeliveryRecord reviewed{};
    {
        DeliveryNvs reader(true);
        if (!reader.read(reviewed)) {
            ESP_LOGE(tag,"delivery record: unreadable");
            return false;
        }
    }
    DeliveryState current{};
    if (decode_delivery(reviewed,current) && current.boot_id==boot &&
        current.chat_id==chat && current.bot_id==bot)
        return true;  // already bound: the worker is starting again in this boot
    DeliveryNvs store(true);
    const auto moved=store.rebind(reviewed,boot,chat,bot,true);
    if (moved!=RebindCommit::committed)
        ESP_LOGE(tag,"delivery record: rebind failed (%d)",static_cast<int>(moved));
    return moved==RebindCommit::committed;
}

bool live(void*) {
    return !cancel.load() && qualified && qualified() &&
           station_ready() && station_local_target(meter) &&
           clock_plausible() && bound_shelly_snapshot().target==meter;
}
MainsState measured_state(ShellyHealth health) {
    switch (health) {
    case ShellyHealth::measured_present: return MainsState::present;
    case ShellyHealth::measured_partial: return MainsState::partial;
    case ShellyHealth::measured_absent: return MainsState::absent;
    default: return MainsState::unknown;
    }
}

std::int64_t unix_time() {
    return clock_plausible()?static_cast<std::int64_t>(std::time(nullptr)):0;
}

// Writes a power cut or its end to the journal, and repeats a failed save.
void note_outage(const ChannelStatus& status) {
    if (!journal.update(status.state,status.since_unix,unix_time(),uptime_ms()))
        ESP_LOGW(tag,"outage journal was not saved");
}

// Text for /outages.
std::string_view outages_now() {
    static OutageReport text;
    return outage_report(journal.journal(),unix_time(),text);
}

// Answer to /chart.
const graphics::VoltageReport* chart_now() { return voltage_day.chart(unix_time()); }

// Answer to /export.
VoltageCsv table_now() { return voltage_table(voltage_day,unix_time()); }

// Text about today, for /today and the evening message.
std::string_view today_now() {
    static VoltageReportText text;
    return day_report(voltage_week,journal.journal(),unix_time(),text);
}

// Text for /week.
std::string_view week_now() {
    static VoltageReportText text;
    return week_report(voltage_week,journal.journal(),unix_time(),text);
}

// Text for /quality.
std::string_view quality_now() {
    static VoltageReportText text;
    return quality_report(voltage_week,unix_time(),text);
}

// Text for /events.
std::string_view events_now() {
    static VoltageEvents::Text text;
    const auto report=voltage_events.report(text);
    return report.empty()?"Напруга не виходила за межі":report;
}

// The schedule at the end of the channel message, or an empty text.
std::string_view note_now() {
    return schedule_source.message?schedule_source.message():std::string_view{};
}

// Text for /device.
std::string_view device_now() {
    static DeviceText text;
    return device_report(device_facts(),text);
}

void use_settings() {
    in_use=settings.now();
    const auto tenths=[](float volts) { return static_cast<std::uint32_t>(std::lround(volts*10)); };
    shared_limits.store(tenths(in_use.limits.low)<<16 | tenths(in_use.limits.high));
}

// Answers to the commands from is_setting.
std::string_view settings_now(BotCommandKind kind,std::string_view argument) {
    static SettingsEditor::Text text;
    const auto answer=settings.answer(kind,argument,unix_time(),save_changes,text);
    use_settings();
    return answer;
}

// Answers to the commands from is_report.
std::string_view report_now(BotCommandKind kind,std::string_view argument) {
    if (is_setting(kind)) return settings_now(kind,argument);
    switch (kind) {
    case BotCommandKind::today: return today_now();
    case BotCommandKind::week: return week_now();
    case BotCommandKind::quality: return quality_now();
    case BotCommandKind::events: return events_now();
    case BotCommandKind::outages: return outages_now();
    case BotCommandKind::schedule: return note_now();
    case BotCommandKind::device: return device_now();
    default: return {};
    }
}

void save_events() {
    if (!save_voltage_events(voltage_events)) ESP_LOGW(tag,"voltage events were not saved");
}

// Saves the voltage of the week once an hour, so a restart loses an hour of
// it at most and the settings memory does not wear out. The events are saved
// when one ends, and here again in case that has failed.
void save_week() {
    static std::uint64_t saved_hour=0;
    const auto hour=uptime_ms()/3600000;
    if (hour==saved_hour) return;
    saved_hour=hour;
    if (!save_voltage_week(voltage_week)) ESP_LOGW(tag,"voltage of the week was not saved");
    save_events();
}

// Sends a message to the channel once. Its number is saved first: after a
// lost answer or a restart, a missing message is better than a second one.
void post_once(TelegramRuntime& runtime,OnceMessage kind,std::int64_t& last,
               std::int64_t number,std::string_view text) {
    if (number==last || text.empty() || !runtime.can_post() || !live(nullptr)) return;
    last=number;
    const bool silent=in_use.times.quiet.contains(unix_time());
    if (!save_sent(kind,number) || !runtime.post_once(text,silent,live,nullptr,cancel))
        ESP_LOGW(tag,"%s message was not sent",kind==OnceMessage::evening?"evening":"outage");
}

void post_evening_report(TelegramRuntime& runtime) {
    if (const auto day=report_due(in_use.times.report_minute,sent_evening,unix_time()))
        post_once(runtime,OnceMessage::evening,sent_evening,day,today_now());
}

// Warns before a planned outage, but not while there is no power already.
void post_outage_notice(TelegramRuntime& runtime) {
    const auto state=tracker.status().state;
    if (!schedule_source.notice || state==MainsState::unknown || state==MainsState::absent) return;
    const auto notice=schedule_source.notice();
    if (notice.id) post_once(runtime,OnceMessage::outage,sent_outage,notice.id,notice.text);
}

// The channel message right now, from the Shelly reading and the ping
// check (see ChannelTracker). The wall clock is used for "з 14:05".
VoltageProjection channel_now() {
    const auto now=uptime_ms();
    const bool network=station_ready();
    const auto bound=bound_shelly_snapshot();
    const auto health=hybrid_health(hybrid,bound,paired_ping_snapshot(),now,network);
    const auto& status=tracker.update(measured_state(health),
        health==ShellyHealth::suspected_outage,now,unix_time());
    note_outage(status);
    const auto fresh=fresh_measurement(bound.snapshot,now,network);
    if (voltage_alert.update(fresh.observation,in_use.limits,now) && !in_use.paused(unix_time()))
        tracker.repost();
    voltage_day.add(fresh.observation,unix_time());
    voltage_week.add(fresh.observation,unix_time(),in_use.limits);
    if (voltage_events.update(fresh.observation,in_use.limits,unix_time(),now)) save_events();
    save_week();
    auto message=channel_projection(status,fresh,
                                    now,live(nullptr),in_use.limits,
                                    note_now());
    message.silent=in_use.times.quiet.contains(unix_time());
    return message;
}

struct Driver {
    TelegramRuntime runtime{true};
    unsigned logged_failures=0;
    TelegramAdmins admins{};
    bool configure() {
        TelegramProfile p;
        // No admin list means no commands; channel posts still work.
        if (!load_telegram_admins(admins)) ESP_LOGI(tag,"commands off: no admin list");
        return live(nullptr) && load_telegram_profile(true,meter,p) &&
               bind_delivery_to_boot(p.chat(),p.bot()) &&
               runtime.prepare_profile(p,boot,true,
                   static_cast<std::uint64_t>(esp_timer_get_time()/1000));
    }
    // One line for every failed startup check, without the token.
    void log_startup_failure() {
        const auto& failure=runtime.startup_failure();
        if (failure.count==logged_failures) return;
        logged_failures=failure.count;
        ESP_LOGW(tag,"startup check failed: %.*s, HTTP %d; trying again later",
                 static_cast<int>(failure.method.size()),failure.method.data(),failure.status);
    }
    ChainResult step() {
        OutboundArbiter::Lease lease(outbound_https);
        if (!lease) return outbound_https.locked()?ChainResult::locked:ChainResult::idle;
        const auto projection=channel_now();
        // In a pause the bot only answers the admins. The outage journal and
        // the voltage of the week go on.
        const bool paused=in_use.paused(unix_time());
        const auto result=runtime.step(paused?VoltageProjection{}:projection,live,nullptr,cancel);
        if (result!=ChainResult::locked) {
            if (!paused) {
                post_evening_report(runtime);
                post_outage_notice(runtime);
            }
            runtime.poll_commands(projection,live,nullptr,cancel,admins,
                                  {report_now,chart_now,table_now});
        }
        if (!runtime.transport_cleanup_ok()) lease.cleanup_failed();
        return result;
    }
};
// Run the bot until it stops or locks itself. Destroying the driver at
// the end wipes the token from memory.
TelegramPhase run_once() {
    Driver driver;
    TelegramLifecycle lifecycle;
    lifecycle.arm(true);
    while (!lifecycle.terminal()) {
        progress_ms.store(uptime_ms());
        const auto next=lifecycle.step(driver,live(nullptr),cancel.load());
        phase.store(confirmed_phase(next,driver.runtime.verified()));
        driver.log_startup_failure();
        if (!lifecycle.terminal()) vTaskDelay(pdMS_TO_TICKS(250));
    }
    return lifecycle.phase();
}

// A locked bot (damaged record, failed NVS write) starts again after a
// pause instead of restarting the whole board.
constexpr TickType_t relock_pause=pdMS_TO_TICKS(30*60*1000);
constexpr TickType_t cancel_check=pdMS_TO_TICKS(1000);

void run(void*) {
    if (!journal.load()) ESP_LOGI(tag,"outage journal starts empty");
    sent_outage=load_sent(OnceMessage::outage);
    if (!load_voltage_week(voltage_week)) ESP_LOGI(tag,"voltage of the week starts empty");
    if (!load_voltage_events(voltage_events)) ESP_LOGI(tag,"voltage events start empty");
    sent_evening=load_sent(OnceMessage::evening);
    SettingsChanges changes;
    if (load_changes(changes)) ESP_LOGI(tag,"settings from Telegram are in use");
    settings.begin(firmware_settings,changes);
    use_settings();
    while (run_once()==TelegramPhase::locked) {
        ESP_LOGW(tag,"locked; trying again in 30 minutes");
        for (TickType_t waited=0;waited<relock_pause && !cancel.load();waited+=cancel_check) {
            progress_ms.store(uptime_ms());
            vTaskDelay(cancel_check);
        }
        if (cancel.load()) { phase.store(TelegramPhase::stopped); break; }
        phase.store(TelegramPhase::waiting);
    }
    vTaskDelete(nullptr);
}
}

esp_err_t start_telegram_worker(const HybridConfig& config,std::uint64_t boot_id,
                                bool opt_in,TelegramQualifiedGate gate,const ScheduleSource& schedule,
                                const ChannelTimes& times) {
    if (!opt_in || cancel.load()) return ESP_ERR_INVALID_STATE;
    if (!config.enabled || !private_target(config.meter) || !boot_id || !gate)
        return ESP_ERR_INVALID_ARG;
    bool expected=false;
    if (!reserved.compare_exchange_strong(expected,true)) return ESP_ERR_INVALID_STATE;
    hybrid=config;
    hybrid.power_check_uuid={};  // not needed here; may point to freed memory
    meter=config.meter; boot=boot_id; qualified=gate; schedule_source=schedule;
    firmware_settings={config.limits,times};
    progress_ms.store(uptime_ms());
    phase.store(TelegramPhase::waiting);
    if (xTaskCreate(run,"pw_telegram",stack_size,nullptr,3,nullptr)!=pdPASS) {
        phase.store(TelegramPhase::locked);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
VoltageLimits limits_in_use(const VoltageLimits& firmware) {
    const auto packed=shared_limits.load();
    if (!packed) return firmware;
    auto out=firmware;
    out.low=static_cast<float>(packed>>16)/10;
    out.high=static_cast<float>(packed&0xffff)/10;
    return out;
}
void request_telegram_stop() { cancel.store(true); }
TelegramPhase telegram_worker_phase() { return phase.load(); }
bool telegram_worker_stuck(std::uint64_t now) {
    const auto p=phase.load();
    if (p==TelegramPhase::disabled || p==TelegramPhase::stopped) return false;
    const auto last=progress_ms.load();
    return now>last && now-last>telegram_stuck_ms;
}
}
