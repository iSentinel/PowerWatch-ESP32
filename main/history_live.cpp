#include "sdkconfig.h"
#if defined(CONFIG_POWERWATCH_HISTORY_LIVE) && CONFIG_POWERWATCH_HISTORY_LIVE
#include "history_collector.hpp"
#include "local_hybrid.hpp"
#include "shelly_worker.hpp"
#include "wifi_station.hpp"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_log.h"
#include <optional>

namespace {
using namespace powerwatch;
using namespace powerwatch::graphics;
std::optional<HistoryCollector> owner;
IPv4 meter{};
bool fault_logged=false;
static_assert(sizeof(owner)<=4096);
std::uint64_t monotonic_ms() {
    return static_cast<std::uint64_t>(esp_timer_get_time()/1000);
}
std::uint64_t scope_id() {
    const auto high=std::uint64_t{esp_random()}<<32;
    const auto value=high | esp_random();
    return value ? value : 1;
}
bool admitted(const LocalHybrid& local) {
    const auto config=local.config();
    return local.state()==LocalHybridState::running && config.enabled &&
           config.meter==meter && station_local_target(meter);
}
void log_fault() {
    if (owner->locked() && !fault_logged) {
        ESP_LOGW("pw_history", "collection locked after monotonic clock fault");
        fault_logged=true;
    }
}
}
extern "C" void pw_history_live_step(const powerwatch::LocalHybrid& local) {
    if (!owner) {
        const auto config=local.config();
        if (local.state()!=LocalHybridState::running || !config.enabled ||
            !private_target(config.meter) || !station_local_target(config.meter)) return;
        meter=config.meter;
        // Volatile owner label only, not an authenticated boot identity.
        owner.emplace(meter,scope_id(),true);
        ESP_LOGI("pw_history", "volatile collector enabled; capacity=%u",
                 report_max_samples);
    }
    if (!owner->ready(monotonic_ms())) { log_fault(); return; }
    const bool before=admitted(local);
    const auto sample=before ? bound_shelly_snapshot() : BoundMeasurement{};
    const bool after=before && admitted(local);
    const auto result=owner->step(sample,monotonic_ms(),after);
    ESP_LOGD("pw_history", "collection=%d points=%u",static_cast<int>(result),
             static_cast<unsigned>(owner->size()));
    log_fault();
}
#endif
