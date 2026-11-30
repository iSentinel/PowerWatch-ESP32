#include "local_hybrid.hpp"
#include "wifi_station.hpp"
#include "ping_worker.hpp"
#include "shelly_worker.hpp"

namespace powerwatch {
namespace {
struct LocalDriver {
    bool ready(const IPv4& meter,const IPv4& reference) {
        return station_local_target(meter) && station_local_target(reference);
    }
    bool load(const IPv4& meter,ShellyProfile& profile) {
        return load_shelly_profile(true,meter,profile);
    }
    bool start_pair(const IPv4& meter,const IPv4& reference) {
        return ready(meter,reference) &&
            start_paired_ping_worker(meter,reference,true)==ESP_OK;
    }
    bool start_meter(const IPv4& meter,ShellyAuth auth) {
        return station_local_target(meter) &&
            start_shelly_worker(meter,true,auth)==ESP_OK;
    }
};
}
LocalHybridState step_local_hybrid(LocalHybrid& runtime) {
    LocalDriver driver;
    return runtime.step(driver);
}
}
