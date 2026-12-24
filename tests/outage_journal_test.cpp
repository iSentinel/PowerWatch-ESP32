// Host test for the outage journal: recording, a restart in the middle of
// an outage, damaged records, storage and its faults, and the answer to /outages.
#include "journal_nvs.hpp"
#include "kyiv_time.hpp"
#include "nvs.h"
#include "outage_report.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace powerwatch;

namespace {
constexpr auto on = MainsState::present;
constexpr auto off = MainsState::absent;
constexpr std::int64_t hour = 3600;

OutageJournal::Record disk{};
bool stored = false, broken = false;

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
    return broken || (mode == NVS_READONLY && !stored) ? ESP_FAIL : ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t, const char*, void* out, std::size_t* size) {
    assert(*size == sizeof(disk));
    std::memcpy(out, disk.data(), sizeof(disk));
    return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t, const char*, const void* in, std::size_t size) {
    assert(size == sizeof(disk));
    std::memcpy(disk.data(), in, size);
    stored = true;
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
    disk[0] = 9;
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
    std::puts("Outage journal: PASS (recording, restart, failed save, damaged record, days, clock change)");
}
