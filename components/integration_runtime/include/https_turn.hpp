#pragma once
#include "clock_service.hpp"
#include "outbound_lease.hpp"
#include "wifi_station.hpp"

namespace powerwatch {
// Runs one secure request, when it is possible right now: there is Wi-Fi, the
// clock is set (certificates have dates) and no other request is open. Each
// secure connection needs a lot of memory, so there is only one at a time.
// request() returns false when its connection was not released.
// Returns false when the request was not started: try again soon.
template <typename Request>
bool take_https_turn(Request request) {
    if (!station_ready() || !clock_plausible()) return false;
    OutboundArbiter::Lease lease(outbound_https);
    if (!lease) return false;
    if (!request()) lease.cleanup_failed();
    return true;
}
}  // namespace powerwatch
