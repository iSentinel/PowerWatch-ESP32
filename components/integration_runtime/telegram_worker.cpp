#include "worker_stack_diagnostics.hpp"
#include "telegram_worker.hpp"
#include "telegram_runtime.hpp"
#include "outbound_lease.hpp"
#include "wifi_station.hpp"
#include "clock_service.hpp"
#include "shelly_worker.hpp"
#include "ping_worker.hpp"
#include "telegram_availability.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {
namespace {
std::atomic_bool reserved{false}, cancel{false};
std::atomic<TelegramPhase> phase{TelegramPhase::disabled};
IPv4 meter{};
std::uint64_t boot=0;
TelegramQualifiedGate qualified=nullptr;
HybridProfile diagnostic_profile{};

bool live(void*) {
    return !cancel.load() && qualified && qualified() &&
           station_ready() && station_local_target(meter) &&
           clock_plausible() && bound_shelly_snapshot().target==meter;
}
struct Driver {
    TelegramRuntime runtime{true};
    bool configure() {
        TelegramProfile p;
        return live(nullptr) && load_telegram_profile(true,meter,p) &&
               runtime.prepare_profile(p,boot,true,
                   static_cast<std::uint64_t>(esp_timer_get_time()/1000));
    }
    ChainResult step() {
        OutboundArbiter::Lease lease(outbound_https);
        if (!lease) return outbound_https.locked()?ChainResult::locked:ChainResult::idle;
        const auto sample=bound_shelly_snapshot();
        auto notice=MeterNotice::none;
        if (diagnostic_profile.enabled) {
            const auto pair=paired_ping_snapshot();
            const auto now=static_cast<std::uint64_t>(esp_timer_get_time()/1000);
            notice=telegram_availability(diagnostic_profile.config(),sample,pair,now,
                live(nullptr) && station_local_target(diagnostic_profile.reference));
        }
        const auto result=runtime.step(sample,live,nullptr,cancel,notice);
        if (!runtime.transport_cleanup_ok()) lease.cleanup_failed();
        return result;
    }
};
void run(void*) {
    WorkerStackDiagnostics stack{"telegram",12288};
    {
        Driver driver;
        TelegramLifecycle lifecycle;
        lifecycle.arm(true);
        while (!lifecycle.terminal()) {
            phase.store(lifecycle.step(driver,live(nullptr),cancel.load()));
            stack.report();
            if (!lifecycle.terminal()) vTaskDelay(pdMS_TO_TICKS(250));
        }
    } // Destroy the runtime and wipe token before deleting the task.
    vTaskDelete(nullptr);
}
}

esp_err_t start_telegram_worker(const IPv4& target,std::uint64_t boot_id,
                                bool opt_in,TelegramQualifiedGate gate,
                                const HybridProfile* diagnostics) {
    if (!opt_in || cancel.load()) return ESP_ERR_INVALID_STATE;
    if (!private_target(target) || !boot_id || !gate) return ESP_ERR_INVALID_ARG;
    if (diagnostics && (!diagnostics->enabled || !hybrid_profile_valid(*diagnostics) ||
                        diagnostics->meter!=target)) return ESP_ERR_INVALID_ARG;
    bool expected=false;
    if (!reserved.compare_exchange_strong(expected,true)) return ESP_ERR_INVALID_STATE;
    meter=target; boot=boot_id; qualified=gate;
    if (diagnostics) diagnostic_profile=*diagnostics;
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
