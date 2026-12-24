#include "voltage_events.hpp"
#include "kyiv_time.hpp"
#include "text_writer.hpp"
#include <algorithm>
#include <cmath>

namespace powerwatch {
namespace {
constexpr std::uint32_t version = 1;
constexpr std::uint32_t highest_value = 4000;  // 400 V, a higher reading is an error

std::uint32_t seconds_before(std::int64_t now, std::uint64_t ms) {
    return static_cast<std::uint32_t>(now - static_cast<std::int64_t>(ms / 1000));
}

bool valid(const VoltageEvent& event) {
    return event.begin && event.end > event.begin && event.phases && event.phases < 8 &&
           event.lowest <= highest_value && event.highest <= highest_value &&
           (event.lowest || event.highest);
}

// Adds "24.12 14:05–14:17 L1 L3: найнижча 196 В".
void add_event(TextWriter& text, const VoltageEvent& event) {
    schedule::KyivLocal begin{}, end{};
    if (!schedule::utc_to_kyiv(event.begin, begin)) return;
    text.add("\n%02u.%02u %02u:%02u", begin.day, begin.month, begin.hour, begin.minute);
    if (!event.end) text.add(", триває,");
    else if (schedule::utc_to_kyiv(event.end, end)) text.add("–%02u:%02u", end.hour, end.minute);
    for (unsigned i = 0; i < 3; ++i)
        if (event.phases & 1U << i) text.add(" L%u", i + 1);
    text.add(":");
    if (event.lowest) text.add(" найнижча %u В", (event.lowest + 5U) / 10);
    if (event.lowest && event.highest) text.add(",");
    if (event.highest) text.add(" найвища %u В", (event.highest + 5U) / 10);
}
}  // namespace

bool VoltageEvents::update(const Observation& reading, const VoltageLimits& limits,
                           std::int64_t now, std::uint64_t now_ms) {
    detector_.update(reading, limits, now_ms);
    if (detector_.active()) {
        if (!current_.begin && now > 0) current_.begin = seconds_before(now, VoltageAlert::start_ms);
        extend(reading, limits);
        return false;
    }
    if (!current_.begin) {
        // The first seconds belong to the event if the voltage stays outside.
        // Otherwise the jump was too short or the time was never known.
        if (detector_.starting()) extend(reading, limits);
        else current_ = {};
        return false;
    }
    if (now <= 0) return false;
    // The clock may have been corrected, so an end is always after the start.
    current_.end = std::max(seconds_before(now, VoltageAlert::end_ms), current_.begin + 1);
    std::move(events_.begin() + 1, events_.end(), events_.begin());
    events_.back() = current_;
    current_ = {};
    return true;
}

void VoltageEvents::extend(const Observation& reading, const VoltageLimits& limits) {
    for (unsigned i = 0; reading.received && i < reading.phases.size(); ++i) {
        const auto& phase = reading.phases[i];
        const auto level = voltage_level(phase.volts, phase.valid, limits);
        if (level != VoltageLevel::low && level != VoltageLevel::high) continue;
        const auto value = static_cast<std::uint16_t>(std::lround(std::min(phase.volts, 400.0F) * 10));
        current_.phases |= 1U << i;
        if (level == VoltageLevel::high) current_.highest = std::max(current_.highest, value);
        else current_.lowest = current_.lowest ? std::min(current_.lowest, value) : value;
    }
}

std::string_view VoltageEvents::report(Text& out) const {
    TextWriter text(out.data(), out.size());
    text.add("Напруга поза межами");
    if (current_.begin) add_event(text, current_);
    for (auto event = events_.rbegin(); event != events_.rend() && event->begin; ++event)
        add_event(text, *event);
    const bool any = current_.begin || events_.back().begin;
    return any ? text.view() : std::string_view{};
}

VoltageEvents::Record VoltageEvents::record() const {
    Record out{version};
    std::size_t at = 1;
    for (const auto& event : events_) {
        out[at++] = event.begin;
        out[at++] = event.end;
        out[at++] = event.lowest | static_cast<std::uint32_t>(event.highest) << 16;
        out[at++] = event.phases;
    }
    return out;
}

bool VoltageEvents::restore(const Record& record) {
    if (record[0] != version) return false;
    std::array<VoltageEvent, capacity> events{};
    std::size_t at = 1;
    bool any = false;
    for (auto& event : events) {
        event.begin = record[at++];
        event.end = record[at++];
        event.lowest = static_cast<std::uint16_t>(record[at] & 0xffff);
        event.highest = static_cast<std::uint16_t>(record[at++] >> 16);
        event.phases = record[at++];
        const bool unused = !event.begin && !event.end && !event.lowest && !event.highest && !event.phases;
        if (unused ? any : !valid(event)) return false;
        any = any || !unused;
    }
    events_ = events;
    return true;
}
}  // namespace powerwatch
