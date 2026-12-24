#include "board_settings.hpp"
#include "text_writer.hpp"
#include <charconv>
#include <cmath>

namespace powerwatch {
namespace {
constexpr std::int32_t record_version = 1;
constexpr unsigned highest_voltage = 400;  // a higher reading counts as an error

// Two whole numbers with a sign between them, for example "23-7".
struct Pair {
    unsigned first = 0, second = 0;
};

bool read_number(std::string_view text, unsigned& out) {
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, out);
    return result.ec == std::errc{} && result.ptr == end;
}

std::optional<Pair> read_pair(std::string_view text, char sign) {
    const auto at = text.find(sign);
    Pair out;
    if (at == text.npos || !read_number(text.substr(0, at), out.first) ||
        !read_number(text.substr(at + 1), out.second))
        return {};
    return out;
}

// The same rules as in the settings of the ESPHome firmware.
bool usable(const VoltageLimits& limits) { return limits.valid() && limits.high <= highest_voltage; }
bool usable(const QuietHours& quiet) {
    return quiet.start < 24 && quiet.end < 24;  // the same hour twice: off
}
bool usable(int report_minute) { return report_minute >= -1 && report_minute < 24 * 60; }

std::optional<VoltageLimits> read_limits(std::string_view text) {
    const auto pair = read_pair(text, '-');
    if (!pair) return {};
    VoltageLimits out{};
    out.low = static_cast<float>(pair->first);
    out.high = static_cast<float>(pair->second);
    return usable(out) ? std::optional(out) : std::nullopt;
}

std::optional<QuietHours> read_quiet(std::string_view text) {
    if (text == "off") return QuietHours{};
    const auto pair = read_pair(text, '-');
    if (!pair || pair->first == pair->second) return {};
    const QuietHours out{pair->first, pair->second};
    return usable(out) ? std::optional(out) : std::nullopt;
}

std::optional<int> read_time(std::string_view text) {
    if (text == "off") return -1;
    const auto pair = read_pair(text, ':');
    if (!pair || pair->first > 23 || pair->second > 59 || text.size() - text.find(':') != 3) return {};
    return static_cast<int>(pair->first * 60 + pair->second);
}

// Puts the value from the command into changes. False when it is wrong.
bool apply(BotCommandKind kind, std::string_view argument, SettingsChanges& changes) {
    const auto put = [](const auto& value, auto& target) {
        if (value) target = value;
        return value.has_value();
    };
    switch (kind) {
    case BotCommandKind::limits: return put(read_limits(argument), changes.limits);
    case BotCommandKind::quiet: return put(read_quiet(argument), changes.quiet);
    case BotCommandKind::report_time: return put(read_time(argument), changes.report_minute);
    case BotCommandKind::defaults: changes = {}; return true;
    default: return false;
    }
}

const char* mark(bool changed) { return changed ? " (змінено тут)" : ""; }

void add_values(const BoardSettings& now, const SettingsChanges& changes, TextWriter& text) {
    text.add("Нормальна напруга: %g–%g В%s\n", static_cast<double>(now.limits.low),
             static_cast<double>(now.limits.high), mark(changes.limits.has_value()));
    const auto& quiet = now.times.quiet;
    if (quiet.start == quiet.end) text.add("Без звуку: вимкнено");
    else text.add("Без звуку: %u:00–%u:00", quiet.start, quiet.end);
    text.add("%s\n", mark(changes.quiet.has_value()));
    const int minute = now.times.report_minute;
    if (minute < 0) text.add("Підсумок дня в канал: вимкнено");
    else text.add("Підсумок дня в канал: %d:%02d", minute / 60, minute % 60);
    text.add("%s\n", mark(changes.report_minute.has_value()));
}
}  // namespace

SettingsRecord changes_record(const SettingsChanges& changes) {
    const auto tenths = [](float volts) { return static_cast<std::int32_t>(std::lround(volts * 10)); };
    const auto limits = changes.limits.value_or(VoltageLimits{});
    const auto quiet = changes.quiet.value_or(QuietHours{});
    return {record_version,
            changes.limits.has_value(), tenths(limits.low), tenths(limits.high),
            changes.quiet.has_value(), static_cast<std::int32_t>(quiet.start),
            static_cast<std::int32_t>(quiet.end),
            changes.report_minute.has_value(), changes.report_minute.value_or(-1)};
}

bool restore_changes(const SettingsRecord& record, SettingsChanges& out) {
    const auto [version, has_limits, low, high, has_quiet, start, end, has_report, minute] = record;
    VoltageLimits limits{};
    limits.low = static_cast<float>(low) / 10;
    limits.high = static_cast<float>(high) / 10;
    const QuietHours quiet{static_cast<unsigned>(start), static_cast<unsigned>(end)};
    if (version != record_version || !usable(limits) || !usable(quiet) || !usable(minute)) return false;
    out = {};
    if (has_limits) out.limits = limits;
    if (has_quiet) out.quiet = quiet;
    if (has_report) out.report_minute = minute;
    return true;
}

void SettingsEditor::begin(const BoardSettings& firmware, const SettingsChanges& saved) {
    firmware_ = firmware;
    changes_ = saved;
}

BoardSettings SettingsEditor::now() const {
    return {changes_.limits.value_or(firmware_.limits),
            {changes_.quiet.value_or(firmware_.times.quiet),
             changes_.report_minute.value_or(firmware_.times.report_minute)}};
}

std::string_view SettingsEditor::result(BotCommandKind kind, std::string_view argument, Save save) {
    if (kind == BotCommandKind::settings) return "Налаштування";
    auto next = changes_;
    if (!apply(kind, argument, next)) return "Не зрозумів значення, нічого не змінено.";
    if (!save(changes_record(next))) return "Не вдалося зберегти, нічого не змінено.";
    changes_ = next;
    return "Збережено.";
}

std::string_view SettingsEditor::answer(BotCommandKind kind, std::string_view argument, Save save,
                                        Text& out) {
    const auto first_line = result(kind, argument, save);
    TextWriter text(out.data(), out.size());
    text.add("%.*s\n\n", static_cast<int>(first_line.size()), first_line.data());
    add_values(now(), changes_, text);
    text.add("\nЗмінити:\n/limits 207-253 — нормальна напруга\n"
             "/quiet 23-7 — години без звуку, /quiet off — вимкнути\n"
             "/report 22:55 — час підсумку, /report off — вимкнути\n"
             "/defaults — повернути значення з прошивки");
    return text.view();
}
}  // namespace powerwatch
