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

// Share of the readings in tenths of a percent. It is rounded up, so a rare
// problem is not shown as zero.
unsigned share(std::uint32_t part, std::uint32_t all) {
    return static_cast<unsigned>((std::uint64_t{part} * 1000 + all - 1) / all);
}

void add_quality(TextWriter& out, const char* name, const std::array<VoltageRange, 3>& phases) {
    out.add("\n\n%s", name);
    for (std::size_t i = 0; i < phases.size(); ++i) {
        const auto& phase = phases[i];
        if (!phase.count) continue;
        const auto below = share(phase.below, phase.count), above = share(phase.above, phase.count);
        out.add("\nL%u: ", static_cast<unsigned>(i + 1));
        if (!below && !above) out.add("завжди в нормі");
        else out.add("нижче %u.%u %%, вище %u.%u %%", below / 10, below % 10, above / 10, above % 10);
    }
}

// The last 7 days with today, the newest first.
struct WeekTotal {
    std::array<const VoltageDayTotal*, VoltageWeek::capacity> days{};
    std::array<VoltageRange, 3> phases{};  // all days together
    std::int64_t start = 0;                // midnight of the oldest day
    bool any = false;
};

// False when the time is not known.
bool week_total(const VoltageWeek& voltage, std::int64_t now, WeekTotal& out) {
    for (std::size_t i = 0; i < out.days.size(); ++i) {
        if (!kyiv_midnight(now, static_cast<int>(i), out.start)) return false;
        const auto* day = out.days[i] = voltage.day(out.start);
        for (std::size_t phase = 0; day && phase < out.phases.size(); ++phase)
            out.phases[phase].add(day->phases[phase]);
        out.any = out.any || day;
    }
    return true;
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
    WeekTotal week;
    if (!week_total(voltage, now, week) || (!week.any && !journal.started())) return {};
    TextWriter text(out.data(), out.size());
    text.add("За 7 днів");
    add_phases(text, week.phases);
    if (journal.started()) add_outages(text, "Без світла", journal.total(week.start, now, now));
    if (week.any) text.add("\n\nПо днях, усі фази разом");
    for (const auto* day : week.days)
        if (day) add_day(text, *day);
    return text.view();
}

std::string_view quality_report(const VoltageWeek& voltage, std::int64_t now,
                                VoltageReportText& out) {
    WeekTotal week;
    if (!week_total(voltage, now, week) || !week.any) return {};
    TextWriter text(out.data(), out.size());
    text.add("Напруга поза межами норми");
    if (const auto* today = week.days[0]) add_quality(text, "Сьогодні", today->phases);
    add_quality(text, "За 7 днів", week.phases);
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
