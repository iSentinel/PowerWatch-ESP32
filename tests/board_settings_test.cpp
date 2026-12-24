// Host test for the settings that an admin changes in Telegram: right and
// wrong values, a pause, a failed save, a restart and a damaged copy.
#include "board_settings.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;

namespace {
SettingsRecord disk{};
bool broken = false;
int saves = 0;
bool save(const SettingsRecord& record) {
    if (broken) return false;
    ++saves;
    disk = record;
    return true;
}

constexpr std::int64_t noon = 1798106400;  // 2026-12-24 12:00 in Kyiv
const BoardSettings firmware{{30, 207, 253}, {{23, 7}, 22 * 60 + 55}};

SettingsEditor started(const SettingsChanges& saved = {}) {
    SettingsEditor editor;
    editor.begin(firmware, saved);
    return editor;
}

std::string ask(SettingsEditor& editor, BotCommandKind kind, std::string_view argument = {},
                std::int64_t now = noon) {
    SettingsEditor::Text text;
    return std::string(editor.answer(kind, argument, now, save, text));
}
bool has(const std::string& text, const char* part) { return text.find(part) != text.npos; }

void show() {
    auto editor = started();
    const auto text = ask(editor, BotCommandKind::settings);
    assert(has(text, "Нормальна напруга: 207–253 В\n"));
    assert(has(text, "Без звуку: 23:00–7:00\n") && has(text, "канал: 22:55\n"));
    assert(has(text, "/defaults") && !has(text, "змінено тут") && !saves);
}

void change() {
    auto editor = started();
    assert(has(ask(editor, BotCommandKind::limits, "198-242"), "198–242 В (змінено тут)"));
    assert(editor.now().limits.low == 198 && editor.now().limits.high == 242);
    assert(editor.now().times.quiet.start == 23);  // the others follow the firmware
    assert(has(ask(editor, BotCommandKind::quiet, "off"), "Без звуку: вимкнено (змінено тут)"));
    assert(editor.now().times.quiet.start == editor.now().times.quiet.end);
    assert(has(ask(editor, BotCommandKind::report_time, "8:05"), "канал: 8:05 (змінено тут)"));
    assert(editor.now().times.report_minute == 8 * 60 + 5);
    ask(editor, BotCommandKind::report_time, "off");
    assert(editor.now().times.report_minute == -1);
    assert(has(ask(editor, BotCommandKind::defaults), "Збережено"));
    assert(editor.now().limits.low == 207 && editor.now().times.report_minute == 22 * 60 + 55);
}

void pause() {
    auto editor = started();
    assert(has(ask(editor, BotCommandKind::settings), "в канал: увімкнено"));
    assert(has(ask(editor, BotCommandKind::pause, "90"), "в канал: пауза до 13:30"));
    const auto end = noon + 90 * 60;
    assert(editor.now().paused(noon) && editor.now().paused(end - 1) && !editor.now().paused(end));
    assert(has(ask(editor, BotCommandKind::settings, {}, end), "в канал: увімкнено"));
    SettingsChanges saved;
    assert(restore_changes(disk, saved) && saved.pause_until == end);  // also after a restart
    for (const auto* text : {"", "0", "1441", "-5", "60m"})
        assert(has(ask(editor, BotCommandKind::pause, text), "нічого не змінено"));
    assert(has(ask(editor, BotCommandKind::pause, "60", 0), "нічого не змінено"));  // no clock
    assert(editor.now().pause_until == end);
    ask(editor, BotCommandKind::pause, "off");
    assert(!editor.now().paused(noon));
}

// The longest answer fits into a message.
void long_answer() {
    auto editor = started();
    ask(editor, BotCommandKind::limits, "198-242");
    ask(editor, BotCommandKind::quiet, "22-10");
    ask(editor, BotCommandKind::pause, "1440");
    BotRequest request;
    const auto text = ask(editor, BotCommandKind::report_time, "22:55");
    assert(has(text, "/defaults") && make_private_reply(5, text, request));
}

void wrong_values() {
    auto editor = started();
    const auto refused = [&](BotCommandKind kind, const char* argument) {
        const int before = saves;
        const bool answer = has(ask(editor, kind, argument), "нічого не змінено");
        return answer && saves == before && editor.now().limits.low == 207 &&
               editor.now().times.quiet.start == 23 &&
               editor.now().times.report_minute == 22 * 60 + 55;
    };
    for (const auto* text : {"", "207", "253-207", "207-207", "30-253", "207-401", "-207-253",
                             "207-253V", "207.5-253", "99999999999-253", "off"})
        assert(refused(BotCommandKind::limits, text));
    for (const auto* text : {"", "23", "7-7", "24-7", "23-24", "23-", "23:7"})
        assert(refused(BotCommandKind::quiet, text));
    for (const auto* text : {"", "22", "24:00", "22:60", "22:5", "22:055", "22-55"})
        assert(refused(BotCommandKind::report_time, text));
}

void failed_save() {
    auto editor = started();
    broken = true;
    assert(has(ask(editor, BotCommandKind::limits, "198-242"), "Не вдалося зберегти"));
    broken = false;
    assert(editor.now().limits.low == 207);
}

// Only the changed values come back, the others follow a new firmware.
void restart() {
    auto editor = started();
    ask(editor, BotCommandKind::defaults);
    ask(editor, BotCommandKind::quiet, "22-8");
    SettingsChanges saved;
    assert(restore_changes(disk, saved) && saved.quiet && !saved.limits && !saved.report_minute);
    SettingsEditor next;
    next.begin({{30, 210, 250}, {{1, 2}, -1}}, saved);
    assert(next.now().times.quiet.start == 22 && next.now().times.quiet.end == 8);
    assert(next.now().limits.low == 210 && next.now().times.report_minute == -1);
    ask(next, BotCommandKind::limits, "198-242");
    ask(next, BotCommandKind::report_time, "off");
    assert(restore_changes(disk, saved) && saved.limits->low == 198 && saved.limits->high == 242);
    assert(saved.report_minute == -1);
}

void damaged_copy() {
    const auto good = changes_record({VoltageLimits{30, 198, 242}, QuietHours{22, 8}, 60, noon});
    SettingsChanges out;
    assert(restore_changes(good, out) && out.report_minute == 60);
    const std::pair<std::size_t, std::int32_t> faults[] = {{0, 2}, {2, -5}, {3, 5000}, {5, -1},
                                                           {6, 24}, {8, 1440}, {8, -2}, {9, -1}};
    for (const auto& [place, value] : faults) {
        auto bad = good;
        bad[place] = value;
        assert(!restore_changes(bad, out) && out.report_minute == 60);
    }
    assert(!restore_changes({}, out));
}
}  // namespace

int main() {
    show();
    change();
    pause();
    long_answer();
    wrong_values();
    failed_save();
    restart();
    damaged_copy();
    std::puts("Settings from Telegram: PASS (values, pause, faults, restart, damaged copy)");
}
