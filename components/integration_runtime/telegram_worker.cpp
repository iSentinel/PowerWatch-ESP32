#include "telegram_worker.hpp"
#include "telegram_runtime.hpp"
#include "outbound_lease.hpp"
#include "wifi_station.hpp"
#include "clock_service.hpp"
#include "shelly_worker.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

namespace powerwatch {
namespace {
std::atomic_bool reserved{false}, cancel{false};
std::atomic<TelegramPhase> phase{TelegramPhase::disabled};
IPv4 meter{};
std::uint64_t boot=0;
TelegramQualifiedGate qualified=nullptr;

constexpr char tag[]="pw_telegram";

// Bind the stored delivery record to this boot before any delivery.
// A new device gets a fresh record; an existing one is moved to the new
// boot only if no message is half-sent (a half-sent one needs a manual
// check, so the worker stays locked). Enabling Telegram in menuconfig is
// the owner's approval for both steps.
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
struct Driver {
    TelegramRuntime runtime{true};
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
    ChainResult step() {
        OutboundArbiter::Lease lease(outbound_https);
        if (!lease) return outbound_https.locked()?ChainResult::locked:ChainResult::idle;
        const auto result=runtime.step(bound_shelly_snapshot(),live,nullptr,cancel);
        if (result!=ChainResult::locked)
            runtime.poll_commands(bound_shelly_snapshot(),live,nullptr,cancel,admins);
        if (!runtime.transport_cleanup_ok()) lease.cleanup_failed();
        return result;
    }
};
void run(void*) {
    {
        Driver driver;
        TelegramLifecycle lifecycle;
        lifecycle.arm(true);
        while (!lifecycle.terminal()) {
            phase.store(lifecycle.step(driver,live(nullptr),cancel.load()));
            if (!lifecycle.terminal()) vTaskDelay(pdMS_TO_TICKS(250));
        }
    } // Destroy the runtime and wipe token before deleting the task.
    vTaskDelete(nullptr);
}
}

esp_err_t start_telegram_worker(const IPv4& target,std::uint64_t boot_id,
                                bool opt_in,TelegramQualifiedGate gate) {
    if (!opt_in || cancel.load()) return ESP_ERR_INVALID_STATE;
    if (!private_target(target) || !boot_id || !gate) return ESP_ERR_INVALID_ARG;
    bool expected=false;
    if (!reserved.compare_exchange_strong(expected,true)) return ESP_ERR_INVALID_STATE;
    meter=target; boot=boot_id; qualified=gate;
    phase.store(TelegramPhase::waiting);
    if (xTaskCreate(run,"pw_telegram",12288,nullptr,3,nullptr)!=pdPASS) {
        phase.store(TelegramPhase::locked);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
void request_telegram_stop() { cancel.store(true); }
TelegramPhase telegram_worker_phase() { return phase.load(); }
}
