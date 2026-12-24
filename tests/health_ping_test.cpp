// Host test for the "I am alive" signal: when it is good or bad, and how
// long the board waits before the next one.
#include "health_ping.hpp"
#include "reply_token.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;

constexpr std::uint64_t minute = 60 * 1000;

// Every phase of the bot, when the owner has turned it on and off.
void phases() {
    using P = TelegramPhase;
    using H = HealthSignal;
    for (const auto phase : {P::disabled, P::waiting, P::running, P::locked, P::stopped}) {
        // Turned off on purpose: the board is well, now and later.
        TelegramHealth off;
        assert(off.update(false, phase, false, minute) == H::healthy);
        assert(off.update(false, phase, false, 60 * minute) == H::healthy);
        // A frozen task is a fault in every phase.
        TelegramHealth frozen;
        assert(frozen.update(true, phase, true, minute) == H::unhealthy);
    }
    assert(TelegramHealth{}.update(true, P::running, false, minute) == H::healthy);
    assert(TelegramHealth{}.update(true, P::locked, false, minute) == H::unhealthy);
    assert(TelegramHealth{}.update(true, P::stopped, false, minute) == H::unhealthy);
}

// A bot that should work but never starts, or does not come back.
void late_start() {
    using P = TelegramPhase;
    using H = HealthSignal;
    for (const auto phase : {P::disabled, P::waiting}) {
        TelegramHealth health;
        assert(health.update(true, phase, false, 0) == H::unknown);
        assert(health.update(true, phase, false, 10 * minute - 1) == H::unknown);
        assert(health.update(true, phase, false, 10 * minute) == H::unhealthy);
        assert(health.update(true, P::running, false, 20 * minute) == H::healthy);
        assert(health.update(true, phase, false, 29 * minute) == H::unknown);
        assert(health.update(true, phase, false, 30 * minute) == H::unhealthy);
    }
}

int main() {
    phases();
    late_start();
    constexpr const char* uuid = "01234567-89ab-cdef-0123-456789abcdef";
    const std::string address = std::string("https://hc-ping.com/") + uuid;
    Endpoint url{};
    assert(healthchecks_endpoint(url, true, uuid, HealthSignal::healthy) && url.data() == address);
    assert(healthchecks_endpoint(url, true, uuid, HealthSignal::unhealthy) &&
           url.data() == address + "/fail");

    assert(!healthchecks_endpoint(url, true, uuid, HealthSignal::unknown));

    assert(health_pause_ms(true, 0) == 5 * 60 * 1000);
    assert(health_pause_ms(false, 0) == 60 * 1000);
    assert(health_pause_ms(false, 120000) == 120000);  // the server asked for more
    assert(health_pause_ms(false, 5000) == 60 * 1000);
    assert(health_pause_ms(true, 600000) == 600000);

    // The service answers 200 with "OK (not found)" for an unknown check.
    OkReply unknown;
    unknown.consume("OK (not found)", 14);
    assert(!healthchecks_accepted(true, true, 200, unknown.matches()));
    std::puts("Health signal: PASS (every bot phase, late start, pauses, unknown check)");
}
