#pragma once
#include "outage_journal.hpp"
#include "voltage_week.hpp"
#include <string_view>

namespace powerwatch {
using VoltageReportText = std::array<char, 640>;

// Text about today: the voltage of every phase and the time without power.
// It is the answer to /today and the evening message in the channel.
// Empty when nothing is known about today. The text points into out.
std::string_view day_report(const VoltageWeek& voltage, const OutageJournal& journal,
                            std::int64_t now, VoltageReportText& out);

// The same for the last 7 days with today, and the range of every day. It is
// the answer to /week.
std::string_view week_report(const VoltageWeek& voltage, const OutageJournal& journal,
                             std::int64_t now, VoltageReportText& out);

// How often the voltage was outside the limits, today and in the last 7 days,
// in percent of the readings. It is the answer to /quality. Every reading is
// compared with the limits of its own time.
std::string_view quality_report(const VoltageWeek& voltage, std::int64_t now,
                                VoltageReportText& out);

// Midnight in Kyiv of today when the evening message must be sent now, or 0.
// minute: when to send it, counted from midnight; negative turns it off.
// last_day: midnight of the day whose message was already sent.
std::int64_t report_due(int minute, std::int64_t last_day, std::int64_t now);
}  // namespace powerwatch
