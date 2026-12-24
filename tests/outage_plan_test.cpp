// Host test for the outage schedule: reading the public file in small
// pieces, refusing damaged files, the next change, and the texts for the
// screen and Telegram, also the one before an outage.
#include "outage_mirror.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
using namespace powerwatch::schedule;

namespace {
// 2026-12-24 00:00 in Kyiv (winter, UTC+2).
constexpr std::int64_t midnight = 1798063200;
constexpr std::int64_t day_s = 24 * 3600;
constexpr std::int64_t at(int hour, int minute) { return midnight + hour * 3600 + minute * 60; }

// All hours have power, except for the given "hour": "code" pairs.
std::string day(std::int64_t start, const std::string& group,
                const std::vector<std::pair<int, std::string>>& other) {
    std::string hours;
    for (int hour = 1; hour <= 24; ++hour) {
        std::string code = "yes";
        for (const auto& [at_hour, value] : other)
            if (at_hour == hour) code = value;
        hours += (hour > 1 ? ", " : "") + ("\"" + std::to_string(hour)) + "\": \"" + code + "\"";
    }
    return "\"" + std::to_string(start) + "\": {\n \"GPV9.1\": {\"1\": \"new code\"},\n \"GPV" +
           group + "\": {" + hours + "}}";
}

std::string file(const std::string& days, const std::string& notice = "null",
                 const std::string& ok = "true") {
    return "{\"regionId\": \"kyiv\", \"fact\": {\"data\": {" + days +
           "}, \"today\": 1}, \"preset\": {\"data\": {\"GPV1.1\": {\"1\": {\"1\": \"no\"}}}, "
           "\"list\": [1, \"a\\\"b\", {\"x\": []}]}, \"attention\": " + notice +
           ", \"lastUpdateStatus\": {\"status\": \"parsed\", \"ok\": " + ok +
           "}, \"meta\": {\"schemaVersion\": \"1.0.0\"}}\n";
}

bool read(const std::string& text, OutagePlan& plan, std::size_t piece = 7,
          const char* group = "1.1") {
    OutageMirrorParser parser(group);
    for (std::size_t i = 0; i < text.size(); i += piece)
        if (!parser.feed(text.data() + i, std::min(piece, text.size() - i))) return false;
    return parser.finish(plan);
}

const std::string today = day(midnight, "1.1", {{1, "no"}, {2, "first"}, {12, "second"}, {13, "no"}});

void reading() {
    OutagePlan plan{};
    for (std::size_t piece : {1, 2, 7, 1024}) {
        plan = {};
        assert(read(file(today), plan, piece));
        assert(plan.count == 1 && plan.days[0].midnight == midnight && !plan.emergency);
        const auto& slots = plan.days[0].slots;
        assert(slots[0] == Slot::scheduled_off && slots[2] == Slot::scheduled_off);
        assert(slots[3] == Slot::scheduled_on && slots[22] == Slot::scheduled_on);
        assert(slots[23] == Slot::scheduled_off && slots[25] == Slot::scheduled_off);
        assert(slots[26] == Slot::scheduled_on);
    }
    assert(read(file(today + "," + day(midnight + day_s, "1.1", {})), plan) && plan.count == 2);
    assert(read(file(today, "{\"text\": \"Введені екстрені відключення\"}"), plan) && plan.emergency);
    assert(read(file(today, "{\"text\": \"Планові роботи\"}"), plan) && !plan.emergency);
}

void rejected() {
    OutagePlan plan{};
    const auto good = file(today);
    assert(!read(good, plan, 7, "2.1"));                              // no such group
    assert(!read(good, plan, 7, ""));                                 // no group set
    assert(!read(file(today, "null", "false"), plan));                // the source failed
    assert(!read(good.substr(0, good.size() - 3), plan));             // cut
    assert(!read(good + "{}", plan));                                 // something extra
    assert(!read(file(day(midnight, "1.1", {{5, "other"}})), plan));  // unknown code
    assert(!read(file(day(midnight + 3600, "1.1", {})), plan));       // not a midnight
    auto missing = good;
    missing.replace(missing.find("\"24\": \"yes\"}}"), 11, "\"25\": \"yes\"");
    assert(!read(missing, plan));  // an hour is missing
    auto region = good;
    region.replace(region.find("kyiv"), 4, "odes");
    assert(!read(region, plan));
}

// The good file with one place changed.
std::string changed(const std::string& from, const std::string& to) {
    auto text = file(today, "{\"text\": \"Планові роботи\"}");
    const auto at = text.find(from);
    assert(at != text.npos);
    return text.replace(at, from.size(), to);
}

// A refused file must leave the previous plan as it was, whatever the size
// of the pieces.
void refused(const std::string& text) {
    for (std::size_t piece : {1, 2, 7, 1024}) {
        OutagePlan plan{};
        plan.count = 1;
        plan.days[0].midnight = 42;
        assert(!read(text, plan, piece));
        assert(plan.count == 1 && plan.days[0].midnight == 42 && !plan.emergency);
    }
}

void damaged() {
    for (const char* text : {"", "}", "{]", "[", "[[[[[[[[[", "{}", "[]", "null ", "{} {}"}) refused(text);
    const std::pair<const char*, const char*> changes[] = {
        // Commas, colons and brackets in a wrong place.
        {"\"kyiv\",", "\"kyiv\""},
        {"\"kyiv\",", "\"kyiv\",,"},
        {"\"kyiv\",", "\"kyiv\":"},
        {"\"regionId\":", "\"regionId\""},
        {"\"regionId\":", "\"regionId\"::"},
        {"\"regionId\":", "\"regionId\","},
        {"\"regionId\":", "\"regionId\": \"kyiv\""},
        {"\"regionId\":", "regionId:"},
        {"{\"regionId\"", "{,\"regionId\""},
        {"{\"regionId\"", "{5: 1, \"regionId\""},
        {"{\"regionId\"", "{{}, \"regionId\""},
        {"{\"x\": []}]", "{\"x\": []},]"},
        {"{\"x\": []}]", "{\"x\": [],}]"},
        {"{\"x\": []}]", "{\"x\": [}]"},
        {"{\"x\": []}]", "{\"x\":}]"},
        {"[1, ", "[1 "},
        {"[1, ", "[, 1, "},
        // Words and texts that are not JSON.
        {"[1, ", "[01, "},
        {"[1, ", "[+1, "},
        {"[1, ", "[1., "},
        {"[1, ", "[1e, "},
        {"[1, ", "[-, "},
        {"[1, ", "[yes, "},
        {"[1, ", "[True, "},
        {"[1, ", "[1\"a\", "},
        {"a\\\"b", "a\\qb"},
        {"a\\\"b", "a\\u12x4b"},
        {"a\\\"b", "a\\u0000b"},
        {"a\\\"b", "a\nb"},
        // Right value of a wrong type.
        {"\"ok\": true", "\"ok\": \"true\""},
        {"\"ok\": true", "\"ok\": 1"},
        {"\"ok\": true", "\"ok\": [true]"},
        {"\"parsed\"", "true"},
        {"\"kyiv\"", "null"},
        {"\"1.0.0\"", "1.0"},
        {"\"13\": \"no\"", "\"13\": null"},
        {"\"13\": \"no\"", "\"13\": [\"no\"]"},
        {"{\"text\": \"Планові роботи\"}", "\"Планові роботи\""},
        {"{\"text\": \"Планові роботи\"}", "[\"Планові роботи\"]"},
        {"\"Планові роботи\"", "1"},
        // The same thing twice.
        {"\"13\": \"no\"", "\"13\": \"no\", \"13\": \"no\""},
        {"\"13\": \"no\"", "\"13\": \"no\", \"\\u0031\\u0033\": \"yes\""},
        {"\"13\": \"no\"", "\"13\": \"no\", \"013\": \"yes\""},
        {"\"ok\": true", "\"ok\": true, \"ok\": true"},
        {"\"kyiv\",", "\"kyiv\", \"regionId\": \"kyiv\","},
        {"\"attention\":", "\"attention\": null, \"attention\":"},
        // A needed field is missing.
        {"\"regionId\"", "\"region\""},
        {"\"attention\"", "\"note\""},
        {"\"status\"", "\"state\""},
    };
    for (const auto& [from, to] : changes) refused(changed(from, to));
    refused(file(today + "," + today));
}

// Unusual but correct JSON is still read.
void allowed() {
    OutagePlan plan{};
    assert(read(changed("[1, ", "[-0.5e+3, 0, 1E2, true, [], {}, \"\", "), plan));
    assert(read(changed("a\\\"b", "\\\\\\/\\b\\f\\n\\r\\t\\u00e9\\ud83d\\ude00"), plan));
    // "екстрені" with every letter written as a code.
    assert(read(changed("Планові",
                        "\\u0435\\u043A\\u0441\\u0442\\u0440\\u0435\\u043d\\u0456"),
                plan) && plan.emergency);
}

std::string line(const OutagePlan& plan, std::int64_t now) {
    PlanLine out{};
    return std::string(plan_line(plan, now, out));
}

void screen() {
    OutagePlan plan{};
    assert(read(file(today), plan));
    assert(line(plan, at(0, 0)) == "Увімк. з 01:30");
    assert(line(plan, at(1, 30)) == "Вимк. з 11:30");
    assert(line(plan, at(11, 29)) == "Вимк. з 11:30");
    assert(line(plan, at(12, 59)) == "Увімк. з 13:00");
    assert(line(plan, at(13, 0)).empty());                  // nothing more today
    assert(line(plan, at(24, 0)).empty());                  // tomorrow is not published
    // Tomorrow starts with an outage.
    assert(read(file(today + "," + day(midnight + day_s, "1.1", {{1, "no"}, {4, "maybe"}})), plan));
    assert(line(plan, at(13, 0)) == "Вимк. з 00:00");
    assert(line(plan, at(24 + 2, 0)) == "Вимк.? з 03:00");
    plan.emergency = true;
    assert(line(plan, at(13, 0)) == "Екстрені вимк.");
    assert(line(OutagePlan{}, at(13, 0)).empty());
}

void telegram() {
    OutagePlan plan{};
    PlanText out{};
    assert(read(file(today), plan));
    assert(plan_text(plan, at(9, 0), out) ==
           "Вимкнення за графіком:\nсьогодні 00:00–01:30, 11:30–13:00");
    assert(plan_text(plan, at(24, 0), out).empty());
    assert(read(file(day(midnight, "1.1", {{24, "maybe"}}) + "," + day(midnight + day_s, "1.1", {})),
                plan));
    plan.emergency = true;
    assert(plan_text(plan, at(9, 0), out) ==
           "Екстрені відключення, графік може не діяти\nВимкнення за графіком:"
           "\nсьогодні 23:00–24:00 (можливо)\nзавтра немає");
    // Too many changes for the message: no text instead of a cut one.
    for (auto& d : plan.days)
        for (std::size_t i = 0; i < day_slots; ++i)
            d.slots[i] = i % 2 ? Slot::possible_off : Slot::scheduled_on;
    assert(plan_text(plan, at(9, 0), out).empty());
}

void before_outage() {
    OutagePlan plan{};
    NoticeText out{};
    const auto notice = [&](std::int64_t now) { return outage_notice(plan, now, out); };
    assert(!notice(at(11, 0)).id);  // no schedule
    assert(read(file(today), plan));  // off 00:00-01:30 and 11:30-13:00
    assert(!notice(at(11, 0) - 1).id && !notice(at(11, 30)).id && !notice(at(12, 0)).id);
    const auto first = notice(at(11, 0));
    assert(first.id == at(11, 30) && first.text ==
           "За графіком світло вимкнуть о 11:30 і ввімкнуть о 13:00\nЦе прогноз, час може змінитися");
    assert(notice(at(11, 30) - 1).id == first.id);
    // Around midnight, first without and then with a schedule for tomorrow.
    const auto late = day(midnight, "1.1", {{24, "no"}});
    const auto next = day(midnight + day_s, "1.1", {{1, "no"}, {5, "no"}, {9, "maybe"}});
    assert(read(file(late), plan));
    assert(notice(at(22, 45)).text ==
           "За графіком світло вимкнуть о 23:00\nЦе прогноз, час може змінитися");
    assert(read(file(late + "," + next), plan));
    plan.emergency = true;
    assert(notice(at(22, 45)).text == "За графіком світло вимкнуть о 23:00 і ввімкнуть о 01:00\n"
                                      "Зараз екстрені відключення, графік може не діяти");
    assert(!notice(at(23, 45)).id && notice(at(27, 45)).id == at(28, 0));
    assert(!notice(at(31, 45)).id);  // only possible
    // An outage that begins at midnight is announced the evening before.
    assert(read(file(day(midnight, "1.1", {}) + "," + next), plan));
    assert(notice(at(23, 30)).id == at(24, 0));
    assert(notice(at(23, 30)).text.find("о 00:00 і ввімкнуть о 01:00") != std::string_view::npos);
}
}  // namespace

int main() {
    reading();
    rejected();
    damaged();
    allowed();
    screen();
    telegram();
    before_outage();
    std::puts("Outage schedule: PASS (file in pieces, bad files, next change, texts, warning)");
}
