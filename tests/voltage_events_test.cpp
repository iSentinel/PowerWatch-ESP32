// Host test for the answer to /events: start and end, values and phases, the
// limit of ten events, a restart and a damaged copy.
#include "kyiv_time.hpp"
#include "voltage_events.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;

namespace {
constexpr std::int64_t noon = 1798106400;  // 2026-12-24 12:00 in Kyiv

struct Board {
    VoltageEvents events;
    std::int64_t now = noon;
    std::uint64_t ms = 1000;

    // One reading a second. Returns how many events have ended.
    int feed(int seconds, float l1, float l2 = 230, float l3 = 230) {
        int ended = 0;
        for (int i = 0; i < seconds; ++i, ++now, ms += 1000)
            ended += events.update({{{{l1, true}, {l2, true}, {l3, true}}}, ms, true}, {}, now, ms);
        return ended;
    }
    std::string text() const {
        VoltageEvents::Text out;
        return std::string(events.report(out));
    }
};

void one_event() {
    Board board;
    assert(board.text().empty());
    assert(!board.feed(10, 200) && !board.feed(50, 230) && board.text().empty());  // too short
    assert(!board.feed(60, 200) && !board.feed(1, 196.4F, 230, 199));
    assert(board.text() == "Напруга поза межами\n24.12 12:01, триває, L1 L3: найнижча 196 В");
    board.feed(59, 200);
    assert(board.feed(60, 230) == 1);
    assert(board.text() == "Напруга поза межами\n24.12 12:01–12:03 L1 L3: найнижча 196 В");
    // The next one begins soon: no pause as between two alerts.
    board.feed(30, 230, 261);
    board.feed(30, 200, 230);
    assert(board.feed(31, 230) == 1);
    assert(board.text().find("\n24.12 12:04–12:05 L1 L2: найнижча 200 В, найвища 261 В\n24.12 12:01") !=
           std::string::npos);
}

// The first 15 seconds decide if this is an event. Their values belong to it.
void first_seconds() {
    Board board;
    board.feed(1, 230, 170, 262);
    assert(!board.feed(13, 200) && board.text().empty());
    assert(!board.feed(46, 200) && board.feed(60, 230) == 1);
    assert(board.text() ==
           "Напруга поза межами\n24.12 12:00–12:01 L1 L2 L3: найнижча 170 В, найвища 262 В");
    // Values of a shorter jump are forgotten, also when a reading is missing.
    board.feed(14, 230, 150, 270);
    board.feed(1, 230);
    board.feed(14, 230, 160, 280);
    assert(!board.events.update({}, {}, board.now, board.ms));
    assert(!board.feed(60, 201) && board.feed(60, 230) == 1);
    const auto text = board.text();
    assert(text.find(" L1: найнижча 201 В\n") != text.npos);
}

// A phase without power, a missing reading and an unknown time are no event.
void not_an_event() {
    Board board;
    assert(!board.feed(60, 0) && board.text().empty());
    assert(!board.events.update({}, {}, board.now, board.ms) && board.text().empty());
    board.now = -1000;
    assert(!board.feed(60, 150) && !board.feed(60, 230) && board.text().empty());
    board.now = noon;  // the event before does not change this one
    assert(!board.feed(60, 200) && board.feed(60, 230) == 1);
    assert(board.text().find("найнижча 200 В") != std::string::npos);
}

void ten_events() {
    Board board;
    for (int i = 0; i < 12; ++i) {
        board.feed(60, 200.0F - i, 260.0F + i, 200);
        assert(board.feed(60, 230) == 1);
    }
    board.feed(60, 150, 300, 150);
    const auto text = board.text();
    assert(text.find("триває") != text.npos && text.find("найнижча 189 В") != text.npos);
    assert(text.find("найнижча 198 В") != text.npos && text.find("найнижча 199 В") == text.npos);
    assert(text.size() < 1024);  // fits into a message
    VoltageEvents restarted;
    assert(restarted.restore(board.events.record()));
    assert(restarted.record() == board.events.record());
}

void damaged_copy() {
    Board board;
    assert(board.events.restore(board.events.record()));  // empty
    board.feed(60, 200);
    board.feed(60, 230);
    const auto good = board.events.record();
    constexpr std::size_t last = 1 + 4 * (VoltageEvents::capacity - 1);
    const std::pair<std::size_t, std::uint32_t> faults[] = {
        {0, 2}, {1, 5}, {last, 0}, {last + 1, 0}, {last + 1, good[last]}, {last + 2, 0},
        {last + 2, 4001}, {last + 2, 4001U << 16}, {last + 3, 0}, {last + 3, 8}};
    for (const auto& [place, value] : faults) {
        auto bad = good;
        bad[place] = value;
        VoltageEvents events;
        assert(!events.restore(bad) && events.record() == VoltageEvents{}.record());
    }
}
}  // namespace

int main() {
    one_event();
    first_seconds();
    not_an_event();
    ten_events();
    damaged_copy();
    std::puts("Voltage events: PASS (start, end, values, phases, restart, damaged copy)");
}
