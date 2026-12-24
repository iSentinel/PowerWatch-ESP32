#pragma once
#include "outage_journal.hpp"
#include "text_writer.hpp"
#include <string_view>

namespace powerwatch {
using OutageReport = std::array<char, 384>;

// Answer to /outages: how long there was no power today, yesterday and in
// the last 7 days (today included). Days begin at midnight in Kyiv.
// The text points into out. now: UTC seconds, 0 when the clock is not set.
std::string_view outage_report(const OutageJournal& journal, std::int64_t now, OutageReport& out);

// Adds a line such as "Сьогодні: 2 год 10 хв, відключень: 1".
void add_outages(TextWriter& text, const char* name, const OutageTotal& total);

// Midnight in Kyiv, some days before the day of this moment. False when the
// time is not known.
bool kyiv_midnight(std::int64_t now, int days_back, std::int64_t& out);
}  // namespace powerwatch
