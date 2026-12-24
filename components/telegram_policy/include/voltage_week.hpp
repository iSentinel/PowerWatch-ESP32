#pragma once
#include "power_state.hpp"
#include "voltage_level.hpp"

namespace powerwatch {
// Lowest, highest and average voltage of one phase, in tenths of a volt.
struct VoltageRange {
    std::uint16_t low = 0, high = 0;
    std::uint32_t sum = 0, count = 0;
    std::uint32_t below = 0, above = 0;  // readings outside the voltage limits

    // A reading in tenths of a volt.
    void add(std::uint16_t value, VoltageLevel level);
    void add(const VoltageRange& other);
    std::uint32_t average() const { return count ? sum / count : 0; }
};

struct VoltageDayTotal {
    std::uint32_t midnight = 0;  // start of the day in Kyiv, UTC seconds; 0: empty
    std::uint32_t first = 0;     // time of the first reading
    std::array<VoltageRange, 3> phases{};
};

// Voltage of today and the six days before it. Pure logic without storage:
// save record() from time to time and give it to restore() after a boot.
class VoltageWeek {
public:
    static constexpr std::size_t capacity = 7;
    // Version, then for every day: midnight, first reading, and for every
    // phase the lowest and highest value in one number, the sum, the count, and
    // how many readings were below and above the limits.
    static constexpr std::size_t day_size = 2 + 3 * 5;
    using Record = std::array<std::uint32_t, 1 + day_size * capacity>;

    // Adds a confirmed reading. The same reading is counted once.
    // now: UTC seconds, 0 when the clock is not set. limits: normal voltage.
    void add(const Observation& reading, std::int64_t now, const VoltageLimits& limits = {});

    // The day that begins at this midnight, or nullptr without readings.
    const VoltageDayTotal* day(std::int64_t midnight) const;

    Record record() const;
    // False when the record is damaged; the days then stay as they were.
    bool restore(const Record& record);

private:
    std::size_t place(std::int64_t midnight) const;  // capacity when there is none

    std::array<VoltageDayTotal, capacity> days_{};
    std::size_t newest_ = 0;  // place of the newest day
    std::uint64_t last_reading_ms_ = 0;
};
}  // namespace powerwatch
