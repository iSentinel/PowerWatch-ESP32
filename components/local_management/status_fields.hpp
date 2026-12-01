#pragma once
#include "device_status.hpp"
#include "clock_policy.hpp"

namespace powerwatch::management::detail {
inline const char* supply(Supply s) {
    switch(s) {
    case Supply::pending:return "pending";
    case Supply::present:return "present";
    case Supply::partial:return "partial";
    case Supply::absent:return "absent";
    default:return "unknown";
    }
}
inline const char* service(Service s) {
    switch(s) {
    case Service::disabled:return "disabled";
    case Service::waiting:return "waiting";
    case Service::running:return "running";
    case Service::locked:return "locked";
    case Service::stopped:return "stopped";
    default:return "unknown";
    }
}
inline const char* mode(schedule::Mode m) {
    switch(m) {
    case schedule::Mode::scheduled:return "scheduled";
    case schedule::Mode::emergency:return "emergency";
    default:return "unknown";
    }
}
inline const char* slot(schedule::Slot s) {
    switch(s) {
    case schedule::Slot::scheduled_on:return "planned_on";
    case schedule::Slot::scheduled_off:return "planned_off";
    case schedule::Slot::possible_off:return "possible_off";
    default:return "unknown";
    }
}
inline bool valid_resources(const ResourceSnapshot& r) {
    return r.available && r.internal_min<=r.internal_free &&
        r.internal_largest<=r.internal_free;
}
inline schedule::Slot forecast_slot(const DeviceStatus& s) {
    if(s.forecast_mode!=schedule::Mode::scheduled) return schedule::Slot::unknown;
    switch(s.forecast_slot) {
    case schedule::Slot::scheduled_on: case schedule::Slot::scheduled_off:
    case schedule::Slot::possible_off: return s.forecast_slot;
    default:return schedule::Slot::unknown;
    }
}
inline bool valid_interval_end(const DeviceStatus& s) {
    return forecast_slot(s)!=schedule::Slot::unknown &&
        s.forecast_interval_end>=ClockPolicy::earliest &&
        s.forecast_interval_end<ClockPolicy::latest;
}
}
