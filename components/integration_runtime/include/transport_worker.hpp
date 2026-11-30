#pragma once
#include "transport_mailbox.hpp"
#include "esp_err.h"

namespace powerwatch {
// Single supervisor caller; worker lives until reboot. No boot auto-start.
// Admission must be explicitly authorized and live readiness checked by caller.
esp_err_t start_transport_worker(bool admitted);
bool submit_transport(const Dispatch& request, bool network, bool time_valid);
bool cancel_transport(std::uint64_t token);
bool poll_transport(Completion& result);
}
