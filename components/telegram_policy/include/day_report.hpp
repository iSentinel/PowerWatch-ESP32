#pragma once
#include "outage_journal.hpp"
#include <string_view>

namespace powerwatch {
// Lowest, average and highest voltage since midnight in Kyiv. It is kept in
// memory only, so it starts again after a restart.
class DayVoltage {
public:
    // Adds a confirmed reading. The same reading is counted once.
    // now: UTC seconds, 0 when the clock is not set.
    void add(const Observation& reading, std::int64_t now);

private:
    friend class DayReport;
    struct Phase {
        float low = 0, high = 0;
        double sum = 0;
        std::uint32_t count = 0;
    };
    std::int64_t midnight_ = 0;  // start of this day, UTC seconds
    std::int64_t first_ = 0;     // time of the first reading of this day
    std::uint64_t last_reading_ms_ = 0;
    std::array<Phase, 3> phases_{};
};

// Text about today: the voltage of every phase and the time without power.
// It is the answer to /today and the evening message in the channel.
class DayReport {
public:
    // Empty when nothing is known about today. Valid until the next call.
    std::string_view text(const DayVoltage& voltage, const OutageJournal& journal,
                          std::int64_t now);

private:
    std::array<char, 384> text_{};
};

// Midnight in Kyiv of today when the evening message must be sent now, or 0.
// minute: when to send it, counted from midnight; negative turns it off.
// last_day: midnight of the day whose message was already sent.
std::int64_t report_due(int minute, std::int64_t last_day, std::int64_t now);
}  // namespace powerwatch
