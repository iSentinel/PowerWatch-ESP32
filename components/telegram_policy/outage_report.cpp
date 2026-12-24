#include "outage_report.hpp"
#include "kyiv_time.hpp"

namespace powerwatch {
// Counts from noon, because a day with a clock change has 23 or 25 hours.
bool kyiv_midnight(std::int64_t now, int days_back, std::int64_t& out) {
    schedule::KyivLocal local{};
    if (!schedule::utc_to_kyiv(now, local)) return false;
    local = {local.year, local.month, local.day, 12, 0, 0, 0};
    std::int64_t noon = 0;
    if (!schedule::kyiv_to_utc(local, noon) ||
        !schedule::utc_to_kyiv(noon - days_back * std::int64_t{86400}, local))
        return false;
    return schedule::kyiv_to_utc({local.year, local.month, local.day, 0, 0, 0, 0}, out);
}

void add_outages(TextWriter& text, const char* name, const OutageTotal& total) {
    if (!total.count) {
        text.add("\n%s: не було відключень", name);
        return;
    }
    const auto minutes = total.seconds / 60;
    text.add("\n%s: %lld год %lld хв, відключень: %u", name, static_cast<long long>(minutes / 60),
             static_cast<long long>(minutes % 60), total.count);
}

std::string_view outage_report(const OutageJournal& journal, std::int64_t now, OutageReport& out) {
    std::int64_t today = 0, yesterday = 0, week = 0;
    if (!journal.started() || !kyiv_midnight(now, 0, today) || !kyiv_midnight(now, 1, yesterday) ||
        !kyiv_midnight(now, 6, week))
        return "Журнал відключень ще порожній";
    TextWriter text(out.data(), out.size());
    text.add("Без світла");
    add_outages(text, "Сьогодні", journal.total(today, now, now));
    if (journal.started() < today)
        add_outages(text, "Вчора", journal.total(yesterday, today, now));
    if (journal.started() < yesterday)
        add_outages(text, "За 7 днів", journal.total(week, now, now));
    // A younger journal does not know the whole period yet.
    schedule::KyivLocal first{};
    if (journal.started() > week && schedule::utc_to_kyiv(journal.started(), first))
        text.add("\nЖурнал ведеться з %02u.%02u.%04u %02u:%02u", first.day, first.month, first.year,
                 first.hour, first.minute);
    return text.view();
}
}  // namespace powerwatch
