#pragma once
#include <cstdint>

namespace powerwatch {

// Why the firmware asked for a restart. Stored across resets, so values
// must never be renumbered: only add new ones at the end.
enum class RestartReason : std::uint8_t {
    none = 0,
    lcd_failure = 1,
    button_failure = 2,
    wifi_stopped = 3,
    shelly_latched = 4,
    telegram_latched = 5,  // no longer used; kept so saved numbers keep their meaning
};

const char* restart_reason_name(RestartReason reason);

// How long to wait before a restart. The first few restarts in a row are
// quick. After that the device waits an hour between tries, so a lasting
// fault does not cause a fast reboot loop, but the device never gives up.
struct RestartBudget {
    static constexpr std::uint32_t quick_restarts = 5;
    static constexpr std::uint32_t quick_delay_ms = 3000;
    static constexpr std::uint32_t slow_delay_ms = 60U * 60U * 1000U;

    static std::uint32_t delay_ms(std::uint32_t restarts_in_a_row) {
        return restarts_in_a_row < quick_restarts ? quick_delay_ms
                                                  : slow_delay_ms;
    }
};

// A snapshot of the modules that stop themselves after an uncertain
// error and do not recover until the next boot.
struct ModuleHealth {
    bool wifi_stopped = false;
    bool shelly_latched = false;
    // Telegram is not here on purpose: a stuck bot retries by itself and
    // must not restart the board (screen and Shelly polling still work).
};

enum class SupervisorVerdict { wait, healthy, restart };

// Pure decision logic for the supervisor task. Time is monotonic
// milliseconds since boot. No hardware access, so it runs in host tests.
class SupervisorPolicy {
public:
    // A stopped module gets this long before the restart, so its last
    // log lines can be read on the serial console.
    static constexpr std::uint64_t grace_ms = 5U * 60U * 1000U;
    // After this much uptime with every module working, the boot counts
    // as healthy (quick restart counter reset, OTA image confirmed).
    static constexpr std::uint64_t healthy_after_ms = 10U * 60U * 1000U;

    SupervisorVerdict step(const ModuleHealth& health, std::uint64_t now,
                           RestartReason& reason) {
        reason = first_fault(health);
        if (reason == RestartReason::none) {
            faulty_ = false;
            if (healthy_reported_ || now < healthy_after_ms)
                return SupervisorVerdict::wait;
            healthy_reported_ = true;
            return SupervisorVerdict::healthy;
        }
        if (!faulty_) {
            faulty_ = true;
            fault_since_ = now;
        }
        if (now < fault_since_ || now - fault_since_ < grace_ms)
            return SupervisorVerdict::wait;
        return SupervisorVerdict::restart;
    }

private:
    static RestartReason first_fault(const ModuleHealth& health) {
        if (health.wifi_stopped) return RestartReason::wifi_stopped;
        if (health.shelly_latched) return RestartReason::shelly_latched;
        return RestartReason::none;
    }

    std::uint64_t fault_since_ = 0;
    bool faulty_ = false;
    bool healthy_reported_ = false;
};

}  // namespace powerwatch
