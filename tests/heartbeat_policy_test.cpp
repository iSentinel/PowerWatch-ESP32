#include "heartbeat_policy.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace powerwatch;

int main() {
    constexpr std::string_view id = "01234567-89ab-cdef-0123-456789abcdef";
    Endpoint out{};
    assert(!healthchecks_endpoint(out, false, id, HealthSignal::healthy));
    assert(!healthchecks_endpoint(out, true, id, HealthSignal::unknown));
    assert(!healthchecks_endpoint(out, true, "fake/fail", HealthSignal::healthy));
    assert(healthchecks_endpoint(out, true, id, HealthSignal::healthy));
    assert(std::string_view(out.data()) == "https://hc-ping.com/01234567-89ab-cdef-0123-456789abcdef");
    assert(healthchecks_endpoint(out, true, id, HealthSignal::unhealthy));
    assert(std::string_view(out.data()).substr(56) == "/fail");
    assert(!svitlobot_endpoint(out, false, Supply::direct_mains, "FAKE_KEY"));
    assert(!svitlobot_endpoint(out, true, Supply::backup, "FAKE_KEY"));
    assert(!svitlobot_endpoint(out, true, Supply::unverified, "FAKE_KEY"));
    assert(!svitlobot_endpoint(out, true, Supply::direct_mains, "a&b=c"));
    assert(out[0] == 0);
    assert(svitlobot_endpoint(out, true, Supply::direct_mains, "FAKE_KEY"));
    assert(std::string_view(out.data()).find("channelPing?channel_key=FAKE_KEY") != std::string_view::npos);
    HeartbeatThrottle t;
    assert(!t.admit(Service::svitlobot, 59999));
    assert(t.admit(Service::svitlobot, 60000));
    assert(t.admit(Service::healthchecks, 60000));
    assert(!t.admit(Service::svitlobot, 60001));
    assert(!t.admit(Service::svitlobot, 119999));
    assert(t.admit(Service::svitlobot, 120000));
    assert(!t.admit(Service::svitlobot, 1));
    assert(!t.admit(Service::ping, 120000));
    std::puts("Heartbeat policy: PASS (22 cases)");
}
