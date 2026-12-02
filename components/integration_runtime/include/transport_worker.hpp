#pragma once
#include "transport_mailbox.hpp"
#include "esp_err.h"
#include "https_transport.hpp"

namespace powerwatch {
// Single supervisor caller; worker lives until reboot. No boot auto-start.
// Admission must be explicitly authorized and live readiness checked by caller.
// Live external qualification is mandatory; never infer it from SNTP.
esp_err_t start_transport_worker(bool admitted,HttpsLiveGate gate=nullptr);
// Submissions must identify the same immutable callback bound at start.
bool submit_transport(const Dispatch& request, bool network, bool time_valid,
                      HttpsLiveGate gate=nullptr);
bool cancel_transport(std::uint64_t token);
bool poll_transport(Completion& result);
}
