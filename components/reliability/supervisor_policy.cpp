#include "supervisor_policy.hpp"

namespace powerwatch {

const char* restart_reason_name(RestartReason reason) {
    switch (reason) {
    case RestartReason::none: return "none";
    case RestartReason::lcd_failure: return "lcd_failure";
    case RestartReason::button_failure: return "button_failure";
    case RestartReason::wifi_stopped: return "wifi_stopped";
    case RestartReason::shelly_latched: return "shelly_latched";
    case RestartReason::telegram_latched: return "telegram_latched";
    case RestartReason::telegram_stuck: return "telegram_stuck";
    }
    return "unknown";
}

}  // namespace powerwatch
