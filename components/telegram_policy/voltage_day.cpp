#include "voltage_day.hpp"
#include "kyiv_time.hpp"
#include <cmath>

namespace powerwatch {
namespace {
// The normal voltage and its limits are easy to see on this scale. Values
// outside of it are drawn at its edge.
constexpr std::uint16_t scale_low = 1600, scale_high = 2800;  // tenths of a volt
}  // namespace

void VoltageDay::add(const Observation& reading, std::int64_t now) {
    if (now <= 0 || !reading.received || reading.observed_ms == last_reading_ms_) return;
    last_reading_ms_ = reading.observed_ms;
    const auto number = now / point_s;
    auto& point = points_[static_cast<std::size_t>(number) % points];
    if (point.number != number) point = {number, {}, {}};
    for (std::size_t i = 0; i < reading.phases.size(); ++i) {
        const auto& phase = reading.phases[i];
        if (!phase.valid || !(phase.volts >= 0 && phase.volts <= 400)) continue;
        point.sum[i] += static_cast<std::uint32_t>(std::lround(phase.volts * 10));
        ++point.count[i];
    }
}

const graphics::VoltageReport* VoltageDay::chart(std::int64_t now) {
    const auto first = now / point_s - static_cast<std::int64_t>(points) + 1;
    schedule::KyivLocal start{};
    if (now <= 0 || !schedule::utc_to_kyiv(first * point_s, start)) return nullptr;
    bool any = false;
    for (std::size_t i = 0; i < points; ++i) {
        const auto number = first + static_cast<std::int64_t>(i);
        const auto& point = points_[static_cast<std::size_t>(number) % points];
        for (std::size_t phase = 0; phase < 3; ++phase) {
            const auto count = point.number == number ? point.count[phase] : 0;
            samples_[i][phase] = count ? static_cast<std::uint16_t>(point.sum[phase] / count)
                                       : graphics::missing_voltage;
            any = any || count;
        }
    }
    report_ = {samples_.data(), points};
    report_.low = scale_low;
    report_.high = scale_high;
    report_.start_minute = static_cast<int>(start.hour * 60 + start.minute);
    report_.point_minutes = point_s / 60;
    return any ? &report_ : nullptr;
}
}  // namespace powerwatch
