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

// A sensor must also update when an unchanged reading loses qualification.
// The hybrid display leaves levels invalid on lost network or stale evidence.
struct VoltagePublication {
    std::uint64_t observed_ms{};
    std::array<bool, 3> available{};

    bool update(const Observation& reading, const MonitorModel& model) {
        std::array<bool, 3> next{};
        for (unsigned i = 0; i < next.size(); ++i) {
            const auto& phase = reading.phases[i];
            next[i] = reading.received && phase.valid && phase.volts >= 0 &&
                      phase.volts <= 400 && model.level[i] != VoltageLevel::invalid;
        }
        const bool changed = next != available ||
            (reading.observed_ms != observed_ms && (next[0] || next[1] || next[2]));
        observed_ms = reading.observed_ms;
        available = next;
        return changed;
    }
};

// Pure display projection. Never turn unavailable measurements into zero.
MonitorModel monitor_model(const Observation& sample, MainsState confirmed,
                           std::uint64_t now, bool admitted, bool network);
}
