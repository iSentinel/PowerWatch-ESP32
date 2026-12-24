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
    if (group.empty() || prefix.size() + group.size() >= group_.size()) {
        failed_ = true;
        return;
    }
    std::copy(group.begin(), group.end(), std::copy(prefix.begin(), prefix.end(), group_.begin()));
}

bool OutageMirrorParser::feed(const char* data, std::size_t size) {
    for (std::size_t i = 0; i < size && !failed_; ++i) step(data[i]);
    return !failed_;
}

void OutageMirrorParser::step(char c) {
    switch (state_) {
    case State::text:
        if (c == '"') end_text();
        else if (c == '\\') state_ = State::escape;
        else append(c);
        return;
    case State::escape:  // only the values compared here matter; none has one
        append(c);
        state_ = State::text;
        return;
    case State::word:
        if (c != ',' && c != '}' && c != ']' && c > ' ') return append(c);
        end_word();
        break;  // the character itself still has a meaning
    case State::value: break;
    }
    step_value(c);
}

void OutageMirrorParser::step_value(char c) {
    if (c == ' ' || c == '\n' || c == '\r' || c == '\t') return;
    if (complete_) {
        failed_ = true;  // something after the end of the file
        return;
    }
    switch (c) {
    case '{': return open(true);
    case '[': return open(false);
    case '}': return close(true);
    case ']': return close(false);
    case ',': want_key_ = depth_ && object_[depth_ - 1]; return;
    case ':': want_key_ = false; return;
    default: break;
    }
    length_ = 0;
    state_ = c == '"' ? State::text : State::word;
    if (state_ == State::word) append(c);
}

void OutageMirrorParser::open(bool object) {
    if (depth_ == max_depth) {
        failed_ = true;
        return;
    }
    object_[depth_] = object;
    keys_[depth_].fill(0);
    ++depth_;
    want_key_ = object;
}

void OutageMirrorParser::close(bool object) {
    if (!depth_ || object_[depth_ - 1] != object) {
        failed_ = true;
        return;
    }
    want_key_ = false;
    complete_ = --depth_ == 0;
}

// A longer text is cut: the values needed here are short, and the notice
// names the reason in its first sentence.
void OutageMirrorParser::append(char c) {
    if (length_ < token_.size()) token_[length_++] = c;
}

void OutageMirrorParser::end_text() {
    state_ = State::value;
    const std::string_view text(token_.data(), length_);
    if (!want_key_) return take_value(text);
    auto& name = keys_[depth_ - 1];
    name.fill(0);
    // A name that is too long is left empty, so it never matches.
    if (text.size() < name.size()) std::copy(text.begin(), text.end(), name.begin());
}

void OutageMirrorParser::end_word() {
    state_ = State::value;
    take_value({token_.data(), length_});
}

void OutageMirrorParser::take_value(std::string_view value) {
    if (depth_ == 1 && key(0) == "regionId") region_ok_ = value == "kyiv";
    if (depth_ == 2 && key(0) == "lastUpdateStatus") {
        if (key(1) == "ok") source_ok_ = value == "true";
        if (key(1) == "status") parsed_ok_ = value == "parsed";
    }
    if (depth_ == 2 && key(0) == "meta" && key(1) == "schemaVersion") schema_ok_ = value == "1.0.0";
    if (depth_ == 2 && key(0) == "attention" && key(1) == "text")
        plan_.emergency = names_emergency(value);
    if (depth_ == 5 && key(0) == "fact" && key(1) == "data" && key(3) == group_.data())
        failed_ = !take_slot(value);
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

// One hour of the group: key 2 is the day, key 4 is the hour from 1 to 24.
bool OutageMirrorParser::take_slot(std::string_view value) {
    auto* day = day_of(key(2));
    unsigned hour = 0;
    if (!day || !read_number(key(4), hour) || hour < 1 || hour > 24) return false;
    for (const auto& code : hour_codes) {
        if (code.name != value) continue;
        day->slots[(hour - 1) * 2] = code.first;
        day->slots[(hour - 1) * 2 + 1] = code.second;
        hours_[static_cast<std::size_t>(day - plan_.days.data())] |= 1U << (hour - 1);
        return true;
    }
    return false;  // a new code: its meaning is not known
}

bool OutageMirrorParser::finish(OutagePlan& out) const {
    if (failed_ || !complete_ || !region_ok_ || !source_ok_ || !parsed_ok_ || !schema_ok_ ||
        !plan_.count)
        return false;
    for (std::size_t i = 0; i < plan_.count; ++i)
        if (hours_[i] != all_hours) return false;
    out = plan_;
    return true;
}
}  // namespace powerwatch::schedule
