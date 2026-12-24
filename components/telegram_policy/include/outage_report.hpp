#pragma once
#include "outage_journal.hpp"
#include <string_view>

namespace powerwatch {
using OutageReport = std::array<char, 384>;

// Answer to /outages: how long there was no power today, yesterday and in
// the last 7 days (today included). Days begin at midnight in Kyiv.
// The text points into out. now: UTC seconds, 0 when the clock is not set.
std::string_view outage_report(const OutageJournal& journal, std::int64_t now, OutageReport& out);
}  // namespace powerwatch
