#pragma once
#include "telegram_lifecycle.hpp"
#include "hybrid_monitor.hpp"
#include "board_settings.hpp"
#include "outage_plan.hpp"
#include "esp_err.h"
#include <string_view>

namespace powerwatch {
// Must be a boot-lifetime, thread-safe, nonblocking function. Its result
// attests local runtime, independent time trust and transport qualification.
// No callback or credentials are stored in NVS here.
using TelegramQualifiedGate=bool (*)();
// Where the outage schedule comes from. Called by the Telegram task before
// every step, so the functions must not block.
struct ScheduleSource {
    // Text added at the end of the channel message, or an empty text.
    std::string_view (*message)()=nullptr;
    // Message shortly before a planned outage.
    schedule::OutageNotice (*notice)()=nullptr;
};
// Caller must exclude maintenance/other delivery and transport owners.
// config: the running local monitor (meter, reference, wiring flags, limits).
// An admin can change the limits and the times later, see SettingsEditor.
esp_err_t start_telegram_worker(const HybridConfig& config,std::uint64_t boot,
                                bool opt_in,TelegramQualifiedGate gate,
                                const ScheduleSource& schedule={},
                                const ChannelTimes& times={});
// The voltage limits after a change in Telegram, or firmware when there was
// none. Can be called from any task, for example for the screen.
VoltageLimits limits_in_use(const VoltageLimits& firmware);
void request_telegram_stop();
TelegramPhase telegram_worker_phase();
// One loop pass takes well under a minute (each request has a 10 s
// budget). No pass for this long means the task is frozen.
constexpr std::uint64_t telegram_stuck_ms=5ULL*60ULL*1000ULL;
// True when the running task has made no progress for telegram_stuck_ms.
bool telegram_worker_stuck(std::uint64_t now);
}
