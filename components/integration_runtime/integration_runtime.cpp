#include "integration_runtime.hpp"
#include "dispatch.hpp"
#include "dispatch_transport.hpp"
#include "https_transport.hpp"
#include "clock_service.hpp"
#include "transport_worker.hpp"
#include "runtime_supervisor.hpp"
#include "icmp_probe.hpp"
#include "ping_worker.hpp"
#include "shelly_worker.hpp"
#include "hybrid_monitor.hpp"
#include "hybrid_nvs.hpp"
#include "power_check_runtime.hpp"
#include "wifi_station.hpp"
#include "esp_timer.h"
#include <atomic>

namespace powerwatch {
namespace {
struct WorkerDriver {
    HttpsLiveGate gate=nullptr;
    bool submit(const Dispatch& d, bool network, bool time_valid) {
        return submit_transport(d, network, time_valid,gate);
    }
    bool cancel(std::uint64_t token) { return cancel_transport(token); }
    bool poll(Completion& result) { return poll_transport(result); }
};
}
ShellyHealth step_power_check(HybridSupervisor& supervisor,bool trusted_time,
                              HttpsLiveGate gate) {
    WorkerDriver driver{gate};
    const auto meter=bound_shelly_snapshot();
    const auto pair=paired_ping_snapshot();
    const auto now=static_cast<std::uint64_t>(esp_timer_get_time()/1000);
    return supervisor.step(driver,meter,pair,now,station_ready(),
                           trusted_time && gate && gate() && clock_plausible());
}

bool integration_offline_smoke() {
    // Only test reserved invalid hostname and closed network/time gates.
    // No live service is configured or dispatched from app_main.
    const std::atomic_bool cancelled{true};
    const auto r = https_get("https://example.invalid/fixture", false,
                             false, cancelled);
    DispatchController controller;
    const auto action = controller.tick({}, 0, false, false);
    const auto report = execute_dispatch(action, false, false, cancelled);
    const auto ping = probe_icmp({192, 168, 1, 1}, false, cancelled);
    const auto ping_worker = start_ping_worker({192, 168, 1, 1}, false);
    const auto pair = start_paired_ping_worker({192,168,1,10},{192,168,1,1},false);
    const auto paired = paired_ping_snapshot();
    HybridProfile profile{};
    const bool loaded = load_hybrid_profile(false,profile);
    const auto config=profile.config();
    const auto health = hybrid_health(config,bound_shelly_snapshot(),paired,0,false);
    const auto power = power_check_settings(config,health);
    const auto clock = start_clock(false, false);
    const auto worker = start_transport_worker(false);
    PowerCheckRuntime external;
    step_external_power_check(external,{});
    HybridSupervisor power_supervisor;
    const auto closed = step_power_check(power_supervisor,false);
    RuntimeSupervisor supervisor;
    WorkerDriver driver;
    supervisor.step(driver, {}, 0, false, false);
    return r.error == ESP_ERR_INVALID_STATE && r.cleanup_ok &&
           r.status == 0 && r.body_bytes == 0 &&
           action.request.action == RequestAction::none &&
           report.cleanup_ok && report.rejected && !report.transport_ok &&
           ping.sample == PingSample::local_error && ping.cleanup_ok &&
           ping_worker == ESP_ERR_INVALID_STATE &&
           ping_worker_snapshot().state == PingState::unknown &&
           pair == ESP_ERR_INVALID_STATE &&
           paired.meter_state == PingState::unknown &&
           paired.reference_state == PingState::unknown &&
           external.state()==PowerCheckState::disabled && !external.busy() &&
           closed == ShellyHealth::unknown && !power_supervisor.busy() &&
           !loaded && !profile.enabled && health == ShellyHealth::unknown && !power.healthchecks &&
           clock == ESP_ERR_INVALID_STATE && !clock_plausible() &&
           worker == ESP_ERR_INVALID_STATE && !supervisor.busy() &&
           !supervisor.locked();
}
}
