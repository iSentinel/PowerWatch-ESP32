// Host test for the "I am alive" signal: when it is good or bad, and how
// long the board waits before the next one.
#include "health_ping.hpp"
#include "reply_token.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;

int main() {
    constexpr const char* uuid = "01234567-89ab-cdef-0123-456789abcdef";
    const std::string address = std::string("https://hc-ping.com/") + uuid;
    Endpoint url{};
    assert(healthchecks_endpoint(url, true, uuid, health_signal(false)) && url.data() == address);
    assert(healthchecks_endpoint(url, true, uuid, health_signal(true)) &&
           url.data() == address + "/fail");

    assert(health_pause_ms(true, 0) == 5 * 60 * 1000);
    assert(health_pause_ms(false, 0) == 60 * 1000);
    assert(health_pause_ms(false, 120000) == 120000);  // the server asked for more
    assert(health_pause_ms(false, 5000) == 60 * 1000);
    assert(health_pause_ms(true, 600000) == 600000);

    // The service answers 200 with "OK (not found)" for an unknown check.
    OkReply unknown;
    unknown.consume("OK (not found)", 14);
    assert(!healthchecks_accepted(true, true, 200, unknown.matches()));
    std::puts("Health signal: PASS (good, bad, pauses, unknown check)");
}
