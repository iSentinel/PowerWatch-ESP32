#include "voltage_week.hpp"
#include "outage_report.hpp"
#include <algorithm>
#include <cmath>

namespace powerwatch {
namespace {
constexpr std::uint32_t version = 2;
constexpr std::uint32_t highest = 4000;  // 400 V, a higher reading is an error

bool valid(const VoltageRange& range) {
    if (range.below > range.count || range.above > range.count - range.below) return false;
    if (!range.count) return !range.low && !range.high && !range.sum;
    return range.high <= highest && range.low <= range.average() && range.average() <= range.high;
}
}  // namespace

// A phase without power is not "below the limits": /outages counts that.
void VoltageRange::add(std::uint16_t value, VoltageLevel level) {
    add({value, value, value, 1, level == VoltageLevel::low, level == VoltageLevel::high});
}

void VoltageRange::add(const VoltageRange& other) {
    if (!other.count) return;
    low = count ? std::min(low, other.low) : other.low;
    high = std::max(high, other.high);
    sum += other.sum;
    count += other.count;
    below += other.below;
    above += other.above;
}

void VoltageWeek::add(const Observation& reading, std::int64_t now, const VoltageLimits& limits) {
    std::int64_t midnight = 0;
    if (!reading.received || reading.observed_ms == last_reading_ms_ ||
        !kyiv_midnight(now, 0, midnight))
        return;
    last_reading_ms_ = reading.observed_ms;
    auto today = place(midnight);
    if (today == capacity) {  // a new day takes the place of the oldest one
        today = newest_ = (newest_ + 1) % capacity;
        days_[today] = {static_cast<std::uint32_t>(midnight), static_cast<std::uint32_t>(now), {}};
    }
    for (std::size_t i = 0; i < reading.phases.size(); ++i) {
        const auto& phase = reading.phases[i];
        if (!phase.valid || !(phase.volts >= 0 && phase.volts <= 400)) continue;
        days_[today].phases[i].add(static_cast<std::uint16_t>(std::lround(phase.volts * 10)),
                                   voltage_level(phase.volts, true, limits));
    }
}

std::size_t VoltageWeek::place(std::int64_t midnight) const {
    std::size_t i = 0;
    while (i < capacity && days_[i].midnight != midnight) ++i;
    return i;
}

const VoltageDayTotal* VoltageWeek::day(std::int64_t midnight) const {
    const auto i = place(midnight);
    return i < capacity ? &days_[i] : nullptr;
}

VoltageWeek::Record VoltageWeek::record() const {
    Record out{version};
    std::size_t at = 1;
    for (std::size_t i = 1; i <= capacity; ++i) {  // the oldest day first
        const auto& day = days_[(newest_ + i) % capacity];
        out[at++] = day.midnight;
        out[at++] = day.first;
        for (const auto& phase : day.phases) {
            out[at++] = phase.low | static_cast<std::uint32_t>(phase.high) << 16;
            out[at++] = phase.sum;
            out[at++] = phase.count;
            out[at++] = phase.below;
            out[at++] = phase.above;
        }
    }
    return out;
}

bool VoltageWeek::restore(const Record& record) {
    if (record[0] != version) return false;
    std::array<VoltageDayTotal, capacity> days{};
    std::size_t at = 1;
    std::uint32_t before = 0;
    for (auto& day : days) {
        day.midnight = record[at++];
        day.first = record[at++];
        if (day.first < day.midnight || (before && day.midnight <= before)) return false;
        before = day.midnight;
        for (auto& phase : day.phases) {
            phase.low = static_cast<std::uint16_t>(record[at] & 0xffff);
            phase.high = static_cast<std::uint16_t>(record[at++] >> 16);
            phase.sum = record[at++];
            phase.count = record[at++];
            phase.below = record[at++];
            phase.above = record[at++];
            if (!valid(phase)) return false;
        }
    }
    days_ = days;
    newest_ = capacity - 1;
    return true;
}
}  // namespace powerwatch
