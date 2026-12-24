#pragma once
#include "telegram_lifecycle.hpp"
#include "hybrid_monitor.hpp"
#include "esp_err.h"

namespace powerwatch {
// Must be a boot-lifetime, thread-safe, nonblocking function. Its result
// attests local runtime, independent time trust and transport qualification.
// No callback or credentials are stored in NVS here.
using TelegramQualifiedGate=bool (*)();
// Caller must exclude maintenance/other delivery and transport owners.
// config: the running local monitor (meter, reference, wiring flags).
esp_err_t start_telegram_worker(const HybridConfig& config,std::uint64_t boot,
                                bool opt_in,TelegramQualifiedGate gate);
void request_telegram_stop();
TelegramPhase telegram_worker_phase();
// One loop pass takes well under a minute (each request has a 10 s
// budget). No pass for this long means the task is frozen.
constexpr std::uint64_t telegram_stuck_ms=5ULL*60ULL*1000ULL;
// True when the running task has made no progress for telegram_stuck_ms.
bool telegram_worker_stuck(std::uint64_t now);
}
