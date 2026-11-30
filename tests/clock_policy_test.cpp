#include "clock_policy.hpp"
#include <cassert>
#include <cstdio>
using powerwatch::ClockPolicy;
int main() {
    ClockPolicy p;
    const auto epoch = ClockPolicy::earliest + 1000;
    assert(!p.plausible(epoch, 0));
    assert(!p.observe(0, 100));
    assert(!p.observe(ClockPolicy::latest, 100));
    assert(p.observe(epoch, 100));
    assert(p.plausible(epoch, 100));
    assert(!p.plausible(epoch, 99));
    assert(p.plausible(epoch+10, 10100));
    assert(!p.plausible(epoch+16, 10100));
    assert(!p.plausible(epoch+4, 10100));
    assert(p.plausible(epoch+86400, 100+ClockPolicy::max_age_ms));
    assert(!p.plausible(epoch+86400, 101+ClockPolicy::max_age_ms));
    p.invalidate();
    assert(!p.plausible(epoch, 100));
    std::puts("Clock plausibility: PASS (12 cases)");
}
