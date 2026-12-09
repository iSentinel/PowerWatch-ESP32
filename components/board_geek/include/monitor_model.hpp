#pragma once
#include "power_state.hpp"
#include <array>

namespace powerwatch {
enum class MonitorStatus { unknown, pending, present, partial, absent, suspected_outage, meter_unreachable };

struct MonitorModel {
    std::array<std::array<char, 10>, 3> voltage{};
    MonitorStatus status = MonitorStatus::unknown;
    bool network = false;
};

// Pure display projection. Never turn unavailable measurements into zero.
MonitorModel monitor_model(const Observation& sample, MainsState confirmed,
                           std::uint64_t now, bool admitted, bool network);
}
