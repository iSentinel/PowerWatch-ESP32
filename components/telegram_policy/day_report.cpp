#include "day_report.hpp"
#include "kyiv_time.hpp"
#include "outage_report.hpp"

namespace powerwatch {
namespace {
// A day counts as complete when its first reading came this soon.
constexpr std::int64_t complete_day_s = 15 * 60;

// Whole volts from tenths of a volt.
unsigned volts(std::uint32_t tenths) { return (tenths + 5) / 10; }

void add_phases(TextWriter& out, const std::array<VoltageRange, 3>& phases) {
    for (std::size_t i = 0; i < phases.size(); ++i) {
        const auto& phase = phases[i];
        if (!phase.count) continue;
        out.add("\nL%u: %u–%u В, середня %u В", static_cast<unsigned>(i + 1), volts(phase.low),
                volts(phase.high), volts(phase.average()));
    }
}

// Adds "24.12: 214–236 В", all three phases together.
void add_day(TextWriter& out, const VoltageDayTotal& day) {
    VoltageRange all{};
    for (const auto& phase : day.phases) all.add(phase);
    schedule::KyivLocal local{};
    if (all.count && schedule::utc_to_kyiv(day.midnight, local))
        out.add("\n%02u.%02u: %u–%u В", local.day, local.month, volts(all.low), volts(all.high));
}
}  // namespace

std::string_view day_report(const VoltageWeek& voltage, const OutageJournal& journal,
                            std::int64_t now, VoltageReportText& out) {
    std::int64_t midnight = 0;
    schedule::KyivLocal local{};
    if (!kyiv_midnight(now, 0, midnight) || !schedule::utc_to_kyiv(now, local)) return {};
    const auto* today = voltage.day(midnight);
    if (!today && !journal.started()) return {};
    TextWriter text(out.data(), out.size());
    text.add("Підсумок дня %02u.%02u", local.day, local.month);
    if (today) add_phases(text, today->phases);
    if (journal.started()) add_outages(text, "Без світла", journal.total(midnight, now, now));
    if (today && today->first - midnight > complete_day_s &&
        schedule::utc_to_kyiv(today->first, local))
        text.add("\nНапруга відома з %02u:%02u", local.hour, local.minute);
    return text.view();
}

std::string_view week_report(const VoltageWeek& voltage, const OutageJournal& journal,
                             std::int64_t now, VoltageReportText& out) {
    std::array<const VoltageDayTotal*, VoltageWeek::capacity> days{};
    std::array<VoltageRange, 3> phases{};
    std::int64_t midnight = 0;
    bool any = false;
    for (std::size_t i = 0; i < days.size(); ++i) {
        if (!kyiv_midnight(now, static_cast<int>(i), midnight)) return {};
        days[i] = voltage.day(midnight);
        for (std::size_t phase = 0; days[i] && phase < phases.size(); ++phase)
            phases[phase].add(days[i]->phases[phase]);
        any = any || days[i];
    }
    if (!any && !journal.started()) return {};
    TextWriter text(out.data(), out.size());
    text.add("За 7 днів");
    add_phases(text, phases);
    // midnight is now the start of the oldest of the seven days.
    if (journal.started()) add_outages(text, "Без світла", journal.total(midnight, now, now));
    if (any) text.add("\n\nПо днях, усі фази разом");
    for (const auto* day : days)
        if (day) add_day(text, *day);
    return text.view();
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
