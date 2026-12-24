#pragma once
#include "telegram_lifecycle.hpp"
#include "hybrid_monitor.hpp"
#include "quiet_hours.hpp"
#include "esp_err.h"
#include <string_view>

namespace powerwatch {
// When the channel gets messages. Both are off by default.
struct ChannelTimes {
    QuietHours quiet{};      // new messages make no sound
    int report_minute=-1;    // evening message, minutes from midnight in Kyiv
};
// Must be a boot-lifetime, thread-safe, nonblocking function. Its result
// attests local runtime, independent time trust and transport qualification.
// No callback or credentials are stored in NVS here.
using TelegramQualifiedGate=bool (*)();
// Text added at the end of the channel message, or an empty text. Called by
// the Telegram task before every step, so it must not block.
using TelegramNote=std::string_view (*)();
// Caller must exclude maintenance/other delivery and transport owners.
// config: the running local monitor (meter, reference, wiring flags).
esp_err_t start_telegram_worker(const HybridConfig& config,std::uint64_t boot,
                                bool opt_in,TelegramQualifiedGate gate,
                                TelegramNote note=nullptr,const ChannelTimes& times={});
void request_telegram_stop();
TelegramPhase telegram_worker_phase();
// One loop pass takes well under a minute (each request has a 10 s
// budget). No pass for this long means the task is frozen.
constexpr std::uint64_t telegram_stuck_ms=5ULL*60ULL*1000ULL;
// True when the running task has made no progress for telegram_stuck_ms.
bool telegram_worker_stuck(std::uint64_t now);
}
