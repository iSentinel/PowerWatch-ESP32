#pragma once
#include "power_state.hpp"
#include "voltage_level.hpp"
#include <array>

namespace powerwatch {
enum class MonitorStatus { unknown, pending, present, partial, absent, suspected_outage };
// Telegram bot state for the small "TG" mark: not shown, starting or
// waiting (amber), working (green), locked (red).
enum class TelegramBadge { off, waiting, working, locked };

struct MonitorModel {
    std::array<std::array<char, 10>, 3> voltage{};
    std::array<VoltageLevel, 3> level{};  // "invalid" while there is no reading
    MonitorStatus status = MonitorStatus::unknown;
    bool network = false;
    std::array<char, 6> since{};  // "14:05" when the state began, or empty
    TelegramBadge telegram = TelegramBadge::off;
};

// Pure display projection. Never turn unavailable measurements into zero.
MonitorModel monitor_model(const Observation& sample, MainsState confirmed,
                           std::uint64_t now, bool admitted, bool network);
}
