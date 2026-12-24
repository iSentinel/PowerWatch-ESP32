#pragma once
#include "voltage_alert.hpp"
#include <array>
#include <string_view>

namespace powerwatch {
// One time when the voltage was outside the limits. Values are tenths of a
// volt and only from readings outside the limits.
struct VoltageEvent {
    std::uint32_t begin = 0, end = 0;  // UTC seconds, end is 0 while it goes on
    std::uint16_t lowest = 0;          // 0: never below the limits
    std::uint16_t highest = 0;         // 0: never above the limits
    std::uint32_t phases = 0;          // bit 0: L1, bit 1: L2, bit 2: L3
};

// Remembers the latest finished events. The rules for the start and the end
// are the same as for the alert in the channel, but there is no pause between
// two events. Pure logic without storage: save record() when update() returns
// true and give it to restore() after a boot.
class VoltageEvents {
public:
    static constexpr std::size_t capacity = 10;
    // Version, then for every event, the oldest first: the start, the end,
    // the lowest and highest value in one number, and the phases.
    using Record = std::array<std::uint32_t, 1 + 4 * capacity>;
    using Text = std::array<char, 1024>;

    // reading: see VoltageAlert::update. now: UTC seconds, now_ms: time since
    // the start of the board. Returns true when an event has ended.
    bool update(const Observation& reading, const VoltageLimits& limits, std::int64_t now,
                std::uint64_t now_ms);

    // Answer to /events, the newest event first. Empty when there was none.
    // The text points into out.
    std::string_view report(Text& out) const;

    Record record() const;
    // False when the record is damaged; the events then stay as they were.
    bool restore(const Record& record);

private:
    void extend(const Observation& reading, const VoltageLimits& limits);

    VoltageAlert detector_{0};
    VoltageEvent current_{};  // begin is 0 until an event has started
    std::array<VoltageEvent, capacity> events_{};  // the oldest first, unused ones before it
};
}  // namespace powerwatch
