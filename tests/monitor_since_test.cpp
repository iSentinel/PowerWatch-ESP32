// Host test for the "since 14:05" start time on the voltage page.
#include "monitor_since.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;

int main() {
    using S = MonitorStatus;
    constexpr std::int64_t noon = 1798113600;  // 2026-12-24 14:00 in Kyiv
    StatusSince since;
    assert(since.update(S::unknown, noon) == 0);
    assert(since.update(S::present, noon) == noon);
    assert(since.update(S::unknown, noon + 60) == noon);   // short gap keeps it
    assert(since.update(S::present, noon + 120) == noon);
    assert(since.update(S::suspected_outage, noon + 300) == noon + 300);
    assert(since.update(S::absent, noon + 400) == noon + 300);  // same "no power"
    assert(since.update(S::partial, noon + 500) == noon + 500);
    StatusSince no_clock;
    assert(no_clock.update(S::present, 0) == 0);
    assert(std::string(kyiv_clock(noon).data()) == "14:00");
    assert(std::string(kyiv_clock(noon + 5 * 60 + 59).data()) == "14:05");
    assert(kyiv_clock(0)[0] == 0);
    std::puts("Monitor since: PASS (state groups, gaps, Kyiv clock)");
}
