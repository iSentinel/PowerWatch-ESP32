#include "outage_plan.hpp"
#include "kyiv_time.hpp"
#include "text_writer.hpp"
#include <cstdio>

namespace powerwatch::schedule {
namespace {
// Midnight plus 36 hours is always inside the next day, even when that
// day or this one has 23 or 25 hours.
constexpr std::int64_t into_tomorrow = 36 * 3600;

bool same_date(const KyivLocal& a, const KyivLocal& b) {
    return a.year == b.year && a.month == b.month && a.day == b.day;
}

std::size_t slot_of(const KyivLocal& local) { return local.hour * 2 + local.minute / 30; }

void write_time(std::size_t slot, std::array<char, 6>& out) {
    std::snprintf(out.data(), out.size(), "%02u:%02u", static_cast<unsigned>(slot / 2 % 24),
                  static_cast<unsigned>(slot % 2 * 30));
}

// "сьогодні 00:00–03:30, 05:00–12:30 (можливо)"
void add_day(TextWriter& out, const char* name, const PlanDay& day) {
    out.add("\n%s", name);
    bool any = false;
    for (std::size_t begin = 0; begin < day_slots;) {
        const auto slot = day.slots[begin];
        auto end = begin + 1;
        while (end < day_slots && day.slots[end] == slot) ++end;
        if (slot != Slot::scheduled_on) {
            // The end of the day is written as 24:00, not as 00:00.
            out.add("%s %02u:%02u–%02u:%02u%s", any ? "," : "", static_cast<unsigned>(begin / 2),
                    static_cast<unsigned>(begin % 2 * 30), static_cast<unsigned>(end / 2),
                    static_cast<unsigned>(end % 2 * 30),
                    slot == Slot::possible_off ? " (можливо)" : "");
            any = true;
        }
        begin = end;
    }
    if (!any) out.add(" немає");
}
}  // namespace

const PlanDay* plan_day(const OutagePlan& plan, std::int64_t now) {
    KyivLocal today{}, start{};
    if (!utc_to_kyiv(now, today)) return nullptr;
    for (std::size_t i = 0; i < plan.count; ++i)
        if (utc_to_kyiv(plan.days[i].midnight, start) && same_date(start, today))
            return &plan.days[i];
    return nullptr;
}

PlanChange next_change(const OutagePlan& plan, std::int64_t now) {
    PlanChange change{};
    KyivLocal local{};
    const auto* day = plan_day(plan, now);
    if (!day || !utc_to_kyiv(now, local)) return change;
    const auto current = day->slots[slot_of(local)];
    auto slot = slot_of(local) + 1;
    for (int looked = 0; day && looked < 2; ++looked) {
        for (; slot < day_slots; ++slot) {
            if (day->slots[slot] == current) continue;
            change.next = day->slots[slot];
            write_time(slot, change.time);
            return change;
        }
        day = plan_day(plan, day->midnight + into_tomorrow);
        slot = 0;
    }
    return change;
}

std::string_view plan_line(const OutagePlan& plan, std::int64_t now, PlanLine& out) {
    if (!plan_day(plan, now)) return {};
    TextWriter line(out.data(), out.size());
    if (plan.emergency) {
        line.add("Екстрені вимк.");
        return line.view();
    }
    const auto change = next_change(plan, now);
    switch (change.next) {
    case Slot::scheduled_on: line.add("Увімк. з %s", change.time.data()); break;
    case Slot::scheduled_off: line.add("Вимк. з %s", change.time.data()); break;
    case Slot::possible_off: line.add("Вимк.? з %s", change.time.data()); break;
    default: break;
    }
    return line.view();
}

std::string_view plan_text(const OutagePlan& plan, std::int64_t now, PlanText& out) {
    const auto* today = plan_day(plan, now);
    if (!today) return {};
    TextWriter text(out.data(), out.size());
    if (plan.emergency) text.add("Екстрені відключення, графік може не діяти\n");
    text.add("Вимкнення за графіком:");
    add_day(text, "сьогодні", *today);
    if (const auto* tomorrow = plan_day(plan, today->midnight + into_tomorrow))
        add_day(text, "завтра", *tomorrow);
    return text.view();
}

OutageNotice outage_notice(const OutagePlan& plan, std::int64_t now, NoticeText& out) {
    KyivLocal local{};
    const auto* today = plan_day(plan, now);
    if (!today || !utc_to_kyiv(now, local)) return {};
    const auto* tomorrow = plan_day(plan, today->midnight + into_tomorrow);
    // Half hours from midnight today; the ones of tomorrow follow.
    const auto slot = [&](std::size_t i) {
        if (i < day_slots) return today->slots[i];
        return tomorrow && i < 2 * day_slots ? tomorrow->slots[i - day_slots] : Slot::unknown;
    };
    const auto begin = slot_of(local) + 1;
    if (slot(begin) != Slot::scheduled_off || slot(begin - 1) == Slot::scheduled_off) return {};
    auto end = begin;
    while (slot(end) == Slot::scheduled_off) ++end;
    std::array<char, 6> time{};
    write_time(begin, time);
    TextWriter text(out.data(), out.size());
    text.add("За графіком світло вимкнуть о %s", time.data());
    write_time(end, time);
    // Without a schedule for tomorrow the end of a late outage is not known.
    if (slot(end) != Slot::unknown) text.add(" і ввімкнуть о %s", time.data());
    text.add(plan.emergency ? "\nЗараз екстрені відключення, графік може не діяти"
                            : "\nЦе прогноз, час може змінитися");
    return {today->midnight + static_cast<std::int64_t>(begin) * 1800, text.view()};
}
}  // namespace powerwatch::schedule
