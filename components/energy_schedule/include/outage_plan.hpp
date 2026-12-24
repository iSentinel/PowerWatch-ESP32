#pragma once
#include "energy_schedule.hpp"
#include <string_view>

namespace powerwatch::schedule {
// Published outage schedule of one group: a forecast, never a measurement.
// Every day is 48 half hours of Kyiv clock time, as the operator publishes
// it, so 14:30 is always slot 29, also on days when the clock changes.
constexpr std::size_t day_slots = 48;

struct PlanDay {
    std::int64_t midnight = 0;  // start of the day in Kyiv, UTC seconds
    std::array<Slot, day_slots> slots{};
};

struct OutagePlan {
    std::array<PlanDay, 3> days{};
    std::size_t count = 0;
    bool emergency = false;  // emergency outages: the schedule does not apply
};

// The next planned change, for example "off at 11:30".
struct PlanChange {
    Slot next = Slot::unknown;  // unknown: no change is known
    std::array<char, 6> time{};
};

// The published day that contains this moment, or nullptr.
const PlanDay* plan_day(const OutagePlan& plan, std::int64_t now);

// Looks through today and, when it is published, tomorrow.
PlanChange next_change(const OutagePlan& plan, std::int64_t now);

// Short line for the screen: "Вимк. з 11:30". Empty when there is no
// schedule for today or no change ahead.
using PlanLine = std::array<char, 48>;
std::string_view plan_line(const OutagePlan& plan, std::int64_t now, PlanLine& out);

// Outage hours of today and tomorrow for Telegram. Empty when there is no
// schedule for today.
using PlanText = std::array<char, 480>;
std::string_view plan_text(const OutagePlan& plan, std::int64_t now, PlanText& out);

// Message shortly before a planned outage. It is found up to 30 minutes
// ahead, because outages begin on a half hour. Outages that are only possible
// do not count.
struct OutageNotice {
    std::int64_t id = 0;  // tells outages apart, 0: no outage is near
    std::string_view text{};
};
using NoticeText = std::array<char, 320>;
OutageNotice outage_notice(const OutagePlan& plan, std::int64_t now, NoticeText& out);
}  // namespace powerwatch::schedule
