// Host test for the outage journal: recording, a restart in the middle of
// an outage, damaged records, storage and its faults, the answer
// to /outages, and the texts about the day, the week
// and the board.
#include "day_report.hpp"
#include "device_report.hpp"
#include "journal_nvs.hpp"
#include "kyiv_time.hpp"
#include "nvs.h"
#include "outage_report.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
using namespace powerwatch;

namespace {
constexpr auto on = MainsState::present;
constexpr auto off = MainsState::absent;
constexpr std::int64_t hour = 3600;

std::map<std::string, std::string> disk;  // stored values by key
bool broken = false;

// Kyiv time as UTC seconds.
std::int64_t at(unsigned month, unsigned day, unsigned h, unsigned minute = 0) {
    std::int64_t out = 0;
    assert(schedule::kyiv_to_utc({2026, month, day, h, minute, 0, 0}, out));
    return out;
}

std::string report(const OutageJournal& journal, std::int64_t now) {
    OutageReport out{};
    return std::string(outage_report(journal, now, out));
}
}  // namespace

esp_err_t nvs_open(const char* name, nvs_open_mode_t mode, nvs_handle_t* handle) {
    assert(std::strcmp(name, "pw_journal") == 0);
    *handle = 1;
    return broken || (mode == NVS_READONLY && disk.empty()) ? ESP_FAIL : ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t, const char* key, void* out, std::size_t* size) {
    const auto found = disk.find(key);
    if (found == disk.end()) return ESP_ERR_NVS_NOT_FOUND;
    assert(*size == found->second.size());
    std::memcpy(out, found->second.data(), *size);
    return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t, const char* key, const void* in, std::size_t size) {
    disk[key].assign(static_cast<const char*>(in), size);
    return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
void nvs_close(nvs_handle_t) {}

namespace {
void recording() {
    OutageJournal journal;
    assert(!journal.update(MainsState::unknown, 0, 1000) && !journal.update(off, 0, 0));
    assert(!journal.started());
    assert(journal.update(on, 0, 1000) && journal.started() == 1000);
    assert(!journal.update(on, 1000, 1100));      // nothing new
    assert(journal.update(off, 2000, 2120));      // confirmed 2 minutes later
    assert(!journal.update(MainsState::unknown, 0, 2500) && !journal.update(off, 2000, 2600));
    assert(journal.total(0, 10000, 3000).seconds == 1000);  // still going on
    assert(journal.update(MainsState::partial, 3500, 3500));  // one phase is enough
    assert(journal.total(0, 10000, 9000).seconds == 1500 && journal.total(0, 10000, 9000).count == 1);
    // Only the part inside the period counts.
    assert(journal.total(3000, 3200, 9000).seconds == 200);
    assert(!journal.total(3500, 9000, 9000).count && !journal.total(0, 2000, 9000).count);
}

// The clock is set back while the power is off: no negative time.
void clock_correction() {
    OutageJournal journal;
    assert(journal.update(off, 5000, 5000) && journal.update(on, 4000, 4000));
    assert(journal.total(0, 10000, 10000).seconds == 1);
    assert(journal.update(off, 4500, 4500) && journal.restore(journal.record()));
}

void overflow() {
    OutageJournal journal;
    journal.update(on, 0, 100);
    for (std::int64_t i = 1; i <= 65; ++i) {
        assert(journal.update(off, i * 1000, i * 1000));
        assert(journal.update(on, i * 1000 + 10, i * 1000 + 10));
    }
    assert(journal.total(0, 100000, 100000).count == OutageJournal::capacity);
    assert(journal.started() == 1010);  // the end of the outage that was dropped
    OutageJournal copy;
    assert(copy.restore(journal.record()) && copy.record() == journal.record());
}

void damaged() {
    OutageJournal good;
    good.update(on, 0, 100);
    good.update(off, 200, 200);
    good.update(on, 300, 300);
    good.update(off, 400, 400);
    const auto record = good.record();
    const std::pair<std::size_t, std::uint32_t> changes[] = {
        {0, 2}, {1, 0}, {2, 65}, {3, 0}, {4, 0}, {4, 200}, {5, 250}, {6, 350}};
    for (const auto& [index, value] : changes) {
        auto bad = record;
        bad[index] = value;
        OutageJournal journal;
        assert(!journal.restore(bad) && !journal.started());
    }
}

void restart() {
    StoredJournal before;
    assert(!before.load());  // a new board
    assert(before.update(off, 1000, 1000, 0));
    StoredJournal after;
    assert(after.load());
    assert(after.update(off, 1500, 1500, 0));  // the same outage goes on
    assert(after.update(on, 2000, 2000, 0));
    assert(after.journal().total(0, 3000, 3000).seconds == 1000);
    broken = true;
    assert(!StoredJournal{}.load());
    broken = false;
    VoltageEvents events;
    assert(!load_voltage_events(events) && save_voltage_events(events) && load_voltage_events(events));
    SettingsChanges changes;
    assert(!load_changes(changes));
    assert(save_changes(changes_record({{}, QuietHours{22, 8}, {}, 0})));
    assert(load_changes(changes) && changes.quiet->start == 22 && !changes.limits);
    disk["outages_v1"][0] = 9;
    assert(!after.load() && after.journal().started() == 1000);
}

// The power comes back, but the save fails. It is repeated while nothing
// else changes, so a restart does not bring the finished outage back.
void failed_save() {
    constexpr std::uint64_t minute = 60000;
    StoredJournal journal;
    assert(journal.update(off, 1000, 1000, 0));
    broken = true;
    assert(!journal.update(on, 2000, 2000, 0));
    // Tried again after 1, 5, 30 and 30 minutes, and not between them.
    std::uint64_t now = 0;
    for (const unsigned pause : {1, 5, 30, 30}) {
        now += pause * minute;
        assert(journal.update(on, 2000, 2000, now - 1) && !journal.update(on, 2000, 2000, now));
    }
    StoredJournal stale;
    broken = false;
    assert(stale.load() && stale.journal().total(0, 9000, 9000).seconds == 8000);
    // The next try succeeds. Then nothing more is written.
    assert(journal.update(on, 2000, 2000, now + 30 * minute));
    broken = true;
    assert(journal.update(on, 2000, 2000, now + 90 * minute));
    broken = false;
    StoredJournal restarted;
    assert(restarted.load() && restarted.update(on, 9000, 9000, 0));
    assert(restarted.journal().total(0, 9000, 9000).seconds == 1000);
}

// A new change during a pause is saved at once.
void change_during_pause() {
    StoredJournal journal;
    broken = true;
    assert(!journal.update(off, 1000, 1000, 0));
    broken = false;
    assert(journal.update(on, 2000, 2000, 1));
    StoredJournal restarted;
    assert(restarted.load() && restarted.journal().total(0, 9000, 9000).seconds == 1000);
}

void answer() {
    OutageJournal journal;
    assert(report(journal, at(12, 24, 12)) == "Журнал відключень ще порожній");
    journal.update(on, 0, at(12, 24, 9));
    assert(report(journal, 0) == "Журнал відключень ще порожній");  // no clock
    assert(report(journal, at(12, 24, 12)) ==
           "Без світла\nСьогодні: не було відключень\nЖурнал ведеться з 24.12.2026 09:00");
    // An outage over midnight belongs to both days.
    journal.update(off, at(12, 24, 22), at(12, 24, 22));
    journal.update(on, at(12, 25, 1, 30), at(12, 25, 1, 30));
    journal.update(off, at(12, 25, 10), at(12, 25, 10));
    assert(report(journal, at(12, 25, 10, 45)) ==
           "Без світла\nСьогодні: 2 год 15 хв, відключень: 2\nВчора: 2 год 0 хв, відключень: 1"
           "\nЖурнал ведеться з 24.12.2026 09:00");
    journal.update(on, at(12, 25, 11), at(12, 25, 11));
    // Seven days with today: from December 25 on.
    assert(report(journal, at(12, 31, 12)) ==
           "Без світла\nСьогодні: не було відключень\nВчора: не було відключень"
           "\nЗа 7 днів: 2 год 30 хв, відключень: 2");
}

// October 25 has 25 hours, March 29 has 23.
void clock_change() {
    OutageJournal journal;
    journal.update(off, at(10, 24, 0), at(10, 24, 0));
    assert(report(journal, at(10, 26, 0) + hour).find("Вчора: 25 год 0 хв") != std::string::npos);
    OutageJournal spring;
    spring.update(off, at(3, 28, 0), at(3, 28, 0));
    assert(report(spring, at(3, 30, 0) + hour).find("Вчора: 23 год 0 хв") != std::string::npos);
}

Observation reading(float volts, bool valid = true) {
    static std::uint64_t ms = 0;
    return {{{{volts, valid}, {volts + 5, true}, {volts - 5, true}}}, ++ms, true};
}

void day_text() {
    OutageJournal journal;
    VoltageWeek voltage;
    VoltageReportText out{};
    const auto text = [&](std::int64_t now) {
        return std::string(day_report(voltage, journal, now, out));
    };
    assert(text(at(12, 24, 12)).empty() && text(0).empty());
    voltage.add(reading(100), at(12, 23, 23, 59));  // yesterday
    voltage.add(reading(220), at(12, 24, 0, 1));
    const auto same = reading(236);
    voltage.add(same, at(12, 24, 9));
    voltage.add(same, at(12, 24, 9, 1));  // the same reading again
    voltage.add(reading(0, false), at(12, 24, 10));  // no value for L1
    journal.update(on, 0, at(12, 23, 8));
    journal.update(off, at(12, 24, 11), at(12, 24, 11));
    journal.update(on, 0, at(12, 24, 13, 10));
    assert(text(at(12, 24, 22, 55)) ==
           "Підсумок дня 24.12\nL1: 220–236 В, середня 228 В\nL2: 5–241 В, середня 157 В\n"
           "L3: 215–231 В, середня 223 В\nБез світла: 2 год 10 хв, відключень: 1");
    // The next day has no voltage yet, then it is known from 7:30.
    assert(text(at(12, 25, 7)) == "Підсумок дня 25.12\nБез світла: не було відключень");
    voltage.add(reading(230), at(12, 25, 7, 30));
    assert(text(at(12, 25, 8)).find("Напруга відома з 07:30") != std::string::npos);
}

// Seven days with one reading each, then an eighth one.
void week_text() {
    OutageJournal journal;
    VoltageWeek voltage;
    VoltageReportText out{};
    const auto text = [&](std::int64_t now) {
        return std::string(week_report(voltage, journal, now, out));
    };
    assert(text(at(12, 24, 12)).empty() && text(0).empty());
    for (unsigned day = 17; day <= 24; ++day) voltage.add(reading(210.4F + day - 17), at(12, day, 9));
    journal.update(off, at(12, 17, 22), at(12, 17, 22));
    journal.update(on, 0, at(12, 18, 1));  // only one hour is inside the week
    // The 17th is too old. The day in the middle has the values of one reading.
    assert(text(at(12, 24, 12)) ==
           "За 7 днів\nL1: 211–217 В, середня 214 В\nL2: 216–222 В, середня 219 В\n"
           "L3: 206–212 В, середня 209 В\nБез світла: 1 год 0 хв, відключень: 1\n\n"
           "По днях, усі фази разом\n24.12: 212–222 В\n23.12: 211–221 В\n22.12: 210–220 В\n"
           "21.12: 209–219 В\n20.12: 208–218 В\n19.12: 207–217 В\n18.12: 206–216 В");
    // After a restart the same day goes on.
    disk.clear();
    VoltageWeek restarted;
    assert(!load_voltage_week(restarted) && save_voltage_week(voltage));
    assert(load_voltage_week(restarted) && restarted.record() == voltage.record());
    restarted.add(reading(300), at(12, 24, 13));
    const auto* today = restarted.day(at(12, 24, 0));
    assert(today->phases[0].count == 2 && today->phases[0].high == 3000);
    assert(today->first == at(12, 24, 9) && !restarted.day(at(12, 17, 0)));
    // The clock goes back over midnight for a moment: no second entry.
    restarted.add(reading(230), at(12, 25, 0));
    restarted.add(reading(230), at(12, 24, 23, 59));
    assert(today->phases[0].count == 3 && restarted.day(at(12, 19, 0)));
    assert(!restarted.day(at(12, 18, 0)));
}

// Yesterday one high reading (L2). Today three: some low, and once L3 without power.
void quality_text() {
    VoltageWeek voltage;
    VoltageReportText out{};
    const auto text = [&](std::int64_t now) { return std::string(quality_report(voltage, now, out)); };
    assert(text(at(12, 24, 12)).empty() && text(0).empty());
    voltage.add(reading(236), at(12, 23, 9), {30, 210, 240});  // L2 has 241 V
    assert(text(at(12, 24, 1)).find("Сьогодні") == std::string::npos);
    voltage.add(reading(230), at(12, 24, 9));
    voltage.add(reading(204), at(12, 24, 10));  // L1 and L3 are low, L2 is not
    voltage.add(reading(30), at(12, 24, 11), {30, 32, 253});  // L3 has 25 V: no power
    assert(text(at(12, 24, 12)) ==
           "Напруга поза межами норми\n\nСьогодні\nL1: нижче 66.7 %, вище 0.0 %\n"
           "L2: завжди в нормі\nL3: нижче 33.4 %, вище 0.0 %\n\n"
           "За 7 днів\nL1: нижче 50.0 %, вище 0.0 %\nL2: нижче 0.0 %, вище 25.0 %\n"
           "L3: нижче 25.0 %, вище 0.0 %");
    VoltageWeek restarted;
    assert(restarted.restore(voltage.record()) && restarted.record() == voltage.record());
}

void device_text() {
    DeviceFacts facts;
    facts.uptime_s = 2 * 86400 + 3 * 3600 + 4 * 60 + 5;
    facts.start_reason = "перезапуск програмою";
    facts.memory_free = 120 * 1024;
    facts.memory_lowest = 95 * 1024;
    facts.stack_lowest = 4200;
    DeviceText out{};
    assert(device_report(facts, out) ==
           "Плата працює 2 дн 3 год 4 хв\nПричина запуску: перезапуск програмою\n"
           "Вільна пам'ять: 120 КБ, найменше було 95 КБ\nЗапас стека Telegram: 4200 байт");
    facts.wifi_dbm = -61;
    assert(device_report(facts, out).find("\nWi-Fi: -61 дБм\n") != std::string_view::npos);
}

void damaged_week() {
    VoltageWeek good;
    good.add(reading(230), at(12, 23, 9));
    good.add(reading(230), at(12, 24, 9));
    const auto record = good.record();
    constexpr std::size_t day = 1 + VoltageWeek::day_size * 6;  // the newest one
    const std::pair<std::size_t, std::uint32_t> changes[] = {
        {0, 1}, {day, 0}, {day, record[day - VoltageWeek::day_size]}, {day + 1, 1},
        {day + 2, 0}, {day + 2, 4001U << 16}, {day + 3, 9}, {day + 4, 0},
        {day + 5, 2}, {day + 6, 2}};
    for (const auto& [index, value] : changes) {
        auto bad = record;
        bad[index] = value;
        VoltageWeek week;
        assert(!week.restore(bad) && !week.day(at(12, 24, 0)));
    }
}

void evening_time() {
    constexpr int minute = 22 * 60 + 55;
    const auto today = at(12, 24, 0), evening = at(12, 24, 22, 55);
    assert(!report_due(minute, 0, evening - 1) && report_due(minute, 0, evening) == today);
    assert(report_due(minute, at(12, 23, 0), at(12, 24, 23, 59)) == today);
    assert(!report_due(minute, today, evening) && !report_due(minute, 0, at(12, 25, 0)));
    assert(!report_due(-1, 0, evening) && !report_due(minute, 0, 0));
    disk.clear();
    assert(!load_sent(OnceMessage::evening) && save_sent(OnceMessage::evening, today));
    assert(load_sent(OnceMessage::evening) == today && !load_sent(OnceMessage::outage));
}
}  // namespace

int main() {
    recording();
    clock_correction();
    overflow();
    damaged();
    restart();
    failed_save();
    change_during_pause();
    answer();
    clock_change();
    day_text();
    week_text();
    quality_text();
    damaged_week();
    device_text();
    evening_time();
    std::puts("Outage journal: PASS (recording, restart, failed save, damaged record, days, clock change, day, week and board report)");
}
