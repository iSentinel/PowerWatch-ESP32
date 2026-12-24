#pragma once
#include "power_state.hpp"
#include "voltage_report.hpp"

namespace powerwatch {
// Average voltage of the last 24 hours for the answer to /chart: 120 points,
// 12 minutes each. It is kept in memory only, so it starts again after a
// restart. A time without readings, such as a power cut, stays empty.
class VoltageDay {
public:
    static constexpr std::size_t points = graphics::report_max_samples;
    static constexpr std::int64_t point_s = 24 * 3600 / points;

    // Adds a confirmed reading. The same reading is counted once.
    // now: UTC seconds, 0 when the clock is not set.
    void add(const Observation& reading, std::int64_t now);

    // Start of the oldest point that chart() shows, UTC seconds.
    static constexpr std::int64_t first_point(std::int64_t now) {
        return (now / point_s - static_cast<std::int64_t>(points) + 1) * point_s;
    }

    // Chart that ends now, or nullptr when there is nothing to show. It is
    // valid until the next call.
    const graphics::VoltageReport* chart(std::int64_t now);

private:
    struct Point {
        std::int64_t number = -1;  // counted from 1970, tells old points apart
        std::array<std::uint32_t, 3> sum{};  // tenths of a volt
        std::array<std::uint16_t, 3> count{};
    };
    std::array<Point, points> points_{};
    std::uint64_t last_reading_ms_ = 0;
    std::array<graphics::VoltageSample, points> samples_{};
    graphics::VoltageReport report_{};
};
}  // namespace powerwatch
