#include "outage_mirror.hpp"
#include "kyiv_time.hpp"
#include <algorithm>
#include <charconv>

namespace powerwatch::schedule {
namespace {
constexpr std::uint32_t all_hours = 0xffffff;  // 24 bits

// Names used by the source for the two halves of an hour.
struct HourCode {
    std::string_view name;
    Slot first, second;
};
constexpr HourCode hour_codes[] = {
    {"yes", Slot::scheduled_on, Slot::scheduled_on},
    {"no", Slot::scheduled_off, Slot::scheduled_off},
    {"first", Slot::scheduled_off, Slot::scheduled_on},
    {"second", Slot::scheduled_on, Slot::scheduled_off},
    {"maybe", Slot::possible_off, Slot::possible_off},
    {"mfirst", Slot::possible_off, Slot::scheduled_on},
    {"msecond", Slot::scheduled_on, Slot::possible_off},
};

template <typename Number>
bool read_number(std::string_view text, Number& out) {
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, out);
    return result.ec == std::errc{} && result.ptr == end;
}

bool is_midnight(std::int64_t epoch) {
    KyivLocal local{};
    return utc_to_kyiv(epoch, local) && !local.hour && !local.minute && !local.second;
}

// The notice is free text. It is about emergency outages when it has the
// word "екстрені" or "аварійні" in any form and case.
bool names_emergency(std::string_view notice) {
    return notice.find("кстрен") != notice.npos || notice.find("варійн") != notice.npos;
}
}  // namespace

OutageMirrorParser::OutageMirrorParser(std::string_view group) {
    constexpr std::string_view prefix = "GPV";
    if (group.empty() || prefix.size() + group.size() >= group_.size()) return;
    std::copy(group.begin(), group.end(), std::copy(prefix.begin(), prefix.end(), group_.begin()));
}

// False when the field was already read: two answers cannot both be right.
bool OutageMirrorParser::once(Field field) {
    if (fields_ & field) return false;
    fields_ |= field;
    return true;
}

bool OutageMirrorParser::on_value(JsonKind kind, std::string_view value) {
    if (depth() == 1) return take_field({}, name(0), kind, value);
    if (depth() == 2) return take_field(name(0), name(1), kind, value);
    if (depth() == 5 && name(0) == "fact" && name(1) == "data" && group_[0] &&
        name(3) == group_.data())
        return kind == JsonKind::text && take_slot(value);
    return true;
}

// Fields outside of the schedule. Those that are not needed are skipped.
bool OutageMirrorParser::take_field(std::string_view parent, std::string_view field, JsonKind kind,
                                    std::string_view value) {
    const bool text = kind == JsonKind::text;
    if (parent.empty() && field == "regionId") return text && value == "kyiv" && once(region);
    if (parent == "lastUpdateStatus" && field == "status")
        return text && value == "parsed" && once(status);
    if (parent == "lastUpdateStatus" && field == "ok")
        return kind == JsonKind::boolean && value == "true" && once(status_ok);
    if (parent == "meta" && field == "schemaVersion")
        return text && value == "1.0.0" && once(schema);
    // The notice is an object with a text, or null when there is none.
    if (parent.empty() && field == "attention") return kind == JsonKind::null && once(notice);
    if (parent == "attention" && field == "text") {
        plan_.emergency = names_emergency(value);
        return text && once(notice);
    }
    return true;
}

// The day with this start time. A new one is added while there is room.
PlanDay* OutageMirrorParser::day_of(std::string_view epoch) {
    std::int64_t midnight = 0;
    if (!read_number(epoch, midnight) || !is_midnight(midnight)) return nullptr;
    for (std::size_t i = 0; i < plan_.count; ++i)
        if (plan_.days[i].midnight == midnight) return &plan_.days[i];
    if (plan_.count == plan_.days.size()) return nullptr;
    auto& day = plan_.days[plan_.count++];
    day.midnight = midnight;
    return &day;
}

// One hour of the group: name 2 is the day, name 4 is the hour from 1 to 24.
bool OutageMirrorParser::take_slot(std::string_view value) {
    auto* day = day_of(name(2));
    unsigned hour = 0;
    if (!day || !read_number(name(4), hour) || hour < 1 || hour > 24) return false;
    auto& read = hours_[static_cast<std::size_t>(day - plan_.days.data())];
    if (read & 1U << (hour - 1)) return false;  // the same hour twice
    for (const auto& code : hour_codes) {
        if (code.name != value) continue;
        day->slots[(hour - 1) * 2] = code.first;
        day->slots[(hour - 1) * 2 + 1] = code.second;
        read |= 1U << (hour - 1);
        return true;
    }
    return false;  // a new code: its meaning is not known
}

bool OutageMirrorParser::finish(OutagePlan& out) const {
    if (!complete() || fields_ != all || !plan_.count) return false;
    for (std::size_t i = 0; i < plan_.count; ++i)
        if (hours_[i] != all_hours) return false;
    out = plan_;
    return true;
}
}  // namespace powerwatch::schedule
