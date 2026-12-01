#pragma once
#include "telegram_lifecycle.hpp"
#include "esp_err.h"

namespace powerwatch {
// Must be a boot-lifetime, thread-safe, nonblocking function. Its result
// attests local runtime, independent time trust and transport qualification.
// No callback or credentials are stored in NVS here.
using TelegramQualifiedGate=bool (*)();
// Caller must exclude maintenance/other delivery and transport owners.
esp_err_t start_telegram_worker(const IPv4& meter,std::uint64_t boot,
                                bool opt_in,TelegramQualifiedGate gate);
void request_telegram_stop();
TelegramPhase telegram_worker_phase();
}
