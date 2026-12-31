#include "history_csv.h"
#include <cassert>
#include <limits>
#include <string>

using namespace esphome::powerwatch_history;

static void records() {
    Record row{};
    MeasurementSnapshot sample{};
    assert(encode(row, sample, 0, 10, 1));
    assert(std::string(row.file) == "UNSYNC.CSV");
    assert(std::string(row.line) == ",0000000a,1,,,,unknown\n");
    sample.observation = {{{{0, true}, {230, true}, {231.5F, true}}}, 100, true};
    sample.published_ms = 100;
    sample.state = MainsState::partial;
    assert(encode(row, sample, 1767225600, 10, 100));
    assert(std::string(row.file) == "20260101.CSV");
    assert(std::string(row.line) == "2026-01-01T00:00:00Z,0000000a,100,0.0,230.0,231.5,partial\n");
    assert(encode(row, fresh_measurement(sample, 4101, true), 1767312000, 11, 4101));
    assert(std::string(row.file) == "20260102.CSV");
    assert(std::string(row.line).find(",,,,unknown") != std::string::npos);
    sample.observation.phases[1].volts = std::numeric_limits<float>::quiet_NaN();
    assert(encode(row, sample, 0, 12, 5000));
    assert(std::string(row.line) == ",0000000c,5000,0.0,,231.5,unknown\n");
}

static void files() {
    auto *f = std::tmpfile();
    assert(f);
    assert(append_row(f, "first\n"));
    assert(std::fputs("partial", f) >= 0);
    assert(append_row(f, "next\n"));
    std::rewind(f);
    char data[128]{};
    assert(std::fread(data, 1, sizeof(data) - 1, f) > 0);
    assert(std::string(data) == std::string(HEADER) + "first\npartial\nnext\n");
    assert(std::fclose(f) == 0);
    f = std::tmpfile();
    assert(f && std::fputs("unrelated", f) >= 0);
    assert(!append_row(f, "forbidden\n"));
    assert(std::fclose(f) == 0);
    if (auto *full = std::fopen("/dev/full", "r+")) {
        assert(!append_row(full, "no room\n"));
        std::fclose(full);
    }
}

int main() {
    records();
    files();
    Cadence timer;
    assert(timer.due(0, MainsState::unknown, false));
    timer.finish(1, MainsState::unknown, false, false);
    assert(!timer.due(60000, MainsState::present, true));
    assert(timer.due(60001, MainsState::present, true));
    timer.finish(60001, MainsState::present, true, true);
    assert(!timer.due(60002, MainsState::present, true));
    assert(timer.due(60002, MainsState::absent, true));
    assert(timer.due(60002, MainsState::present, false));
    assert(timer.due(120001, MainsState::present, true));
    std::puts("SD history: PASS (timestamps, validity, append, failure, retry)");
}
