#include "day_report.hpp"
#include "kyiv_time.hpp"
#include "outage_report.hpp"
#include <algorithm>

namespace powerwatch {
namespace {
// A day counts as complete when its first reading came this soon.
constexpr std::int64_t complete_day_s = 15 * 60;
}  // namespace

void DayVoltage::add(const Observation& reading, std::int64_t now) {
    std::int64_t midnight = 0;
    if (!reading.received || reading.observed_ms == last_reading_ms_ ||
        !kyiv_midnight(now, 0, midnight))
        return;
    last_reading_ms_ = reading.observed_ms;
    if (midnight != midnight_) {
        midnight_ = midnight;
        first_ = now;
        phases_ = {};
    }
    for (std::size_t i = 0; i < phases_.size(); ++i) {
        const float volts = reading.phases[i].volts;
        if (!reading.phases[i].valid || !(volts >= 0 && volts <= 400)) continue;
        auto& phase = phases_[i];
        phase.low = phase.count ? std::min(phase.low, volts) : volts;
        phase.high = std::max(phase.high, volts);
        phase.sum += volts;
        ++phase.count;
    }
}

std::string_view DayReport::text(const DayVoltage& voltage, const OutageJournal& journal,
                                 std::int64_t now) {
    std::int64_t midnight = 0;
    schedule::KyivLocal local{};
    if (!kyiv_midnight(now, 0, midnight) || !schedule::utc_to_kyiv(now, local)) return {};
    const bool measured = voltage.midnight_ == midnight;
    if (!measured && !journal.started()) return {};
    TextWriter out(text_.data(), text_.size());
    out.add("Підсумок дня %02u.%02u", local.day, local.month);
    for (std::size_t i = 0; measured && i < voltage.phases_.size(); ++i) {
        const auto& phase = voltage.phases_[i];
        if (!phase.count) continue;
        out.add("\nL%zu: %.0f–%.0f В, середня %.0f В", i + 1, static_cast<double>(phase.low),
                static_cast<double>(phase.high), phase.sum / phase.count);
    }
    if (journal.started()) add_outages(out, "Без світла", journal.total(midnight, now, now));
    if (measured && voltage.first_ - midnight > complete_day_s &&
        schedule::utc_to_kyiv(voltage.first_, local))
        out.add("\nНапруга відома з %02u:%02u", local.hour, local.minute);
    return out.view();
}

std::int64_t report_due(int minute, std::int64_t last_day, std::int64_t now) {
    std::int64_t midnight = 0;
    schedule::KyivLocal local{};
    if (minute < 0 || !kyiv_midnight(now, 0, midnight) || midnight == last_day ||
        !schedule::utc_to_kyiv(now, local))
        return 0;
    return static_cast<int>(local.hour * 60 + local.minute) >= minute ? midnight : 0;
}
}  // namespace powerwatch
