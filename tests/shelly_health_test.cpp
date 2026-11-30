#include "shelly_health.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
int main() {
    using S=ShellyHealth;
    ShellyHealthInput in{};
    assert(shelly_health(in)==S::unknown);
    in.opt_in=in.network_ready=true;
    in.meter=PingState::unreachable;
    in.reference=PingState::reachable;
    assert(shelly_health(in)==S::unknown);
    in.direct_mains_verified=true;
    assert(shelly_health(in)==S::unknown);
    in.reference_independent=true;
    assert(shelly_health(in)==S::suspected_outage);
    assert(power_health_signal(shelly_health(in))==HealthSignal::unhealthy);
    in.reference=PingState::unknown;
    assert(shelly_health(in)==S::unknown);
    in.reference=PingState::unreachable;
    assert(shelly_health(in)==S::unknown);
    in.reference=PingState::reachable;
    in.network_ready=false;
    assert(shelly_health(in)==S::unknown);
    in.network_ready=true;
    in.meter=PingState::unknown;
    assert(shelly_health(in)==S::unknown);
    in.meter=PingState::reachable;
    assert(shelly_health(in)==S::unknown);
    in.measured=MainsState::present;
    assert(shelly_health(in)==S::measured_present);
    assert(power_health_signal(shelly_health(in))==HealthSignal::healthy);
    in.measured=MainsState::partial;
    assert(shelly_health(in)==S::measured_partial);
    assert(power_health_signal(shelly_health(in))==HealthSignal::unhealthy);
    in.measured=MainsState::absent;
    assert(shelly_health(in)==S::measured_absent);
    assert(power_health_signal(shelly_health(in))==HealthSignal::unhealthy);
    in.opt_in=false;
    assert(shelly_health(in)==S::unknown);
    assert(power_health_signal(S::unknown)==HealthSignal::unknown);
    std::puts("Shelly reachability inference: PASS (18 assertions; no packets)");
}
