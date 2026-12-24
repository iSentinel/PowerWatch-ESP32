#include "supervisor_policy.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace {
using powerwatch::ModuleHealth;
using powerwatch::RestartBudget;
using powerwatch::RestartReason;
using powerwatch::SupervisorPolicy;
using powerwatch::SupervisorVerdict;

constexpr auto grace = SupervisorPolicy::grace_ms;
constexpr auto healthy = SupervisorPolicy::healthy_after_ms;

SupervisorVerdict step(SupervisorPolicy& policy, ModuleHealth health,
                       std::uint64_t now, RestartReason expected) {
    RestartReason reason = RestartReason::none;
    const auto verdict = policy.step(health, now, reason);
    assert(reason == expected);
    return verdict;
}

void healthy_boot_is_reported_once() {
    SupervisorPolicy policy;
    const ModuleHealth ok;
    assert(step(policy, ok, 0, RestartReason::none) == SupervisorVerdict::wait);
    assert(step(policy, ok, healthy - 1, RestartReason::none) ==
           SupervisorVerdict::wait);
    assert(step(policy, ok, healthy, RestartReason::none) ==
           SupervisorVerdict::healthy);
    assert(step(policy, ok, healthy + 1, RestartReason::none) ==
           SupervisorVerdict::wait);
}

// The boot is confirmed only after the first good Shelly reading.
void healthy_waits_for_shelly() {
    SupervisorPolicy policy;
    ModuleHealth waiting;
    waiting.shelly_seen = false;
    assert(step(policy, waiting, healthy, RestartReason::none) ==
           SupervisorVerdict::wait);
    assert(step(policy, waiting, 10 * healthy, RestartReason::none) ==
           SupervisorVerdict::wait);  // never a restart, only no confirmation
    assert(step(policy, {}, 10 * healthy + 1, RestartReason::none) ==
           SupervisorVerdict::healthy);
}

// A frozen Telegram task restarts the board after the grace period.
void stuck_telegram_restarts() {
    SupervisorPolicy policy;
    ModuleHealth stuck;
    stuck.telegram_stuck = true;
    const auto r = RestartReason::telegram_stuck;
    assert(step(policy, stuck, 0, r) == SupervisorVerdict::wait);
    assert(step(policy, stuck, grace, r) == SupervisorVerdict::restart);
    assert(std::strcmp(powerwatch::restart_reason_name(r), "telegram_stuck") == 0);
}

void latched_module_restarts_after_grace() {
    SupervisorPolicy policy;
    ModuleHealth shelly;
    shelly.shelly_latched = true;
    const auto r = RestartReason::shelly_latched;
    assert(step(policy, shelly, 1000, r) == SupervisorVerdict::wait);
    assert(step(policy, shelly, 1000 + grace - 1, r) == SupervisorVerdict::wait);
    assert(step(policy, shelly, 1000 + grace, r) == SupervisorVerdict::restart);
}

void recovered_module_resets_grace() {
    SupervisorPolicy policy;
    ModuleHealth shelly;
    shelly.shelly_latched = true;
    const auto r = RestartReason::shelly_latched;
    assert(step(policy, shelly, 0, r) == SupervisorVerdict::wait);
    assert(step(policy, {}, grace / 2, RestartReason::none) ==
           SupervisorVerdict::wait);
    assert(step(policy, shelly, grace, r) == SupervisorVerdict::wait);
    assert(step(policy, shelly, 2 * grace, r) == SupervisorVerdict::restart);
}

void wifi_has_priority_and_no_healthy_while_faulty() {
    SupervisorPolicy policy;
    ModuleHealth all;
    all.wifi_stopped = all.shelly_latched = true;
    assert(step(policy, all, healthy, RestartReason::wifi_stopped) ==
           SupervisorVerdict::wait);
    assert(step(policy, all, healthy + grace, RestartReason::wifi_stopped) ==
           SupervisorVerdict::restart);
}

void clock_going_back_never_restarts() {
    SupervisorPolicy policy;
    ModuleHealth wifi;
    wifi.wifi_stopped = true;
    const auto r = RestartReason::wifi_stopped;
    assert(step(policy, wifi, 5000, r) == SupervisorVerdict::wait);
    assert(step(policy, wifi, 10, r) == SupervisorVerdict::wait);
}

void restart_budget_slows_down() {
    for (std::uint32_t n = 0; n < RestartBudget::quick_restarts; ++n)
        assert(RestartBudget::delay_ms(n) == RestartBudget::quick_delay_ms);
    assert(RestartBudget::delay_ms(RestartBudget::quick_restarts) ==
           RestartBudget::slow_delay_ms);
    assert(RestartBudget::delay_ms(0xFFFFFFFFU) == RestartBudget::slow_delay_ms);
}

void reason_names_are_stable() {
    assert(std::strcmp(powerwatch::restart_reason_name(RestartReason::none),
                       "none") == 0);
    assert(std::strcmp(powerwatch::restart_reason_name(
                           RestartReason::shelly_latched), "shelly_latched") == 0);
    assert(std::strcmp(powerwatch::restart_reason_name(
                           static_cast<RestartReason>(200)), "unknown") == 0);
}
}  // namespace

int main() {
    healthy_boot_is_reported_once();
    healthy_waits_for_shelly();
    stuck_telegram_restarts();
    latched_module_restarts_after_grace();
    recovered_module_resets_grace();
    wifi_has_priority_and_no_healthy_while_faulty();
    clock_going_back_never_restarts();
    restart_budget_slows_down();
    reason_names_are_stable();
    std::puts("Supervisor policy: PASS (9 groups)");
}
