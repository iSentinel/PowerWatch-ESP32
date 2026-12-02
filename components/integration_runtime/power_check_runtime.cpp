#include "power_check_runtime.hpp"
#include "transport_worker.hpp"
#include "clock_service.hpp"
#include "ping_worker.hpp"
#include "shelly_worker.hpp"
#include "wifi_station.hpp"
#include "esp_timer.h"

namespace powerwatch {
namespace {
struct Driver {
    HttpsLiveGate gate;
    bool start() { return start_transport_worker(true,gate)==ESP_OK; }
    bool submit(const Dispatch& d,bool network,bool time) {
        return submit_transport(d,network,time,gate);
    }
    bool cancel(std::uint64_t token) { return cancel_transport(token); }
    bool poll(Completion& result) { return poll_transport(result); }
};
}
void step_external_power_check(PowerCheckRuntime& runtime,
                               PowerCheckAdmission admission,HttpsLiveGate gate) {
    Driver driver{gate};
    const auto meter=bound_shelly_snapshot();
    const auto pair=paired_ping_snapshot();
    admission.network=admission.network && station_ready();
    admission.trusted_time=admission.trusted_time && gate && gate() && clock_plausible();
    const auto now=static_cast<std::uint64_t>(esp_timer_get_time()/1000);
    runtime.step(driver,meter,pair,now,admission);
}
}
