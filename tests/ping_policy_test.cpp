#include "ping_policy.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
int main() {
    PingPolicy p;
    assert(p.state() == PingState::unknown);
    assert(p.observe(PingSample::reply, 0) == PingChange::none);
    assert(p.observe(PingSample::reply, 0) == PingChange::none);
    assert(p.observe(PingSample::reply, 1) == PingChange::none);
    assert(p.observe(PingSample::reply, 2) == PingChange::reachable);
    assert(p.observe(PingSample::timeout, 3) == PingChange::none);
    assert(p.observe(PingSample::reply, 4) == PingChange::none);
    assert(p.observe(PingSample::timeout, 5) == PingChange::none);
    assert(p.observe(PingSample::timeout, 6) == PingChange::none);
    assert(p.observe(PingSample::timeout, 7) == PingChange::unreachable);
    assert(p.observe(PingSample::timeout, 8) == PingChange::none);
    assert(p.tick(9, false) == PingChange::unknown);
    assert(p.observe(PingSample::reply, 8) == PingChange::none);
    assert(p.observe(PingSample::reply, 10) == PingChange::none);
    assert(p.observe(PingSample::reply, 11) == PingChange::none);
    assert(p.observe(PingSample::reply, 12) == PingChange::reachable);
    assert(p.observe(PingSample::local_error, 13) == PingChange::unknown);
    assert(p.observe(PingSample::timeout, 14) == PingChange::none);
    assert(p.observe(PingSample::timeout, 15) == PingChange::none);
    assert(p.observe(PingSample::timeout, 16) == PingChange::unreachable);
    assert(p.tick(90016, true) == PingChange::none);
    assert(p.tick(90017, true) == PingChange::unknown);
    assert(p.state() == PingState::unknown);
    PingPolicy gap;
    assert(gap.observe(PingSample::reply, 1) == PingChange::none);
    assert(gap.observe(PingSample::reply, 2) == PingChange::none);
    assert(gap.observe(PingSample::reply, 90003) == PingChange::none);
    assert(gap.state() == PingState::unknown);
    assert(gap.observe(PingSample::reply, 90004) == PingChange::none);
    assert(gap.observe(PingSample::reply, 90005) == PingChange::reachable);
    assert(gap.observe(PingSample::timeout, 180006) == PingChange::unknown);
    assert(gap.state() == PingState::unknown);
    assert(gap.observe(PingSample::reply, 180007) == PingChange::none);
    assert(gap.observe(PingSample::reply, 180008) == PingChange::none);
    assert(gap.observe(PingSample::reply, 180009) == PingChange::reachable);
    assert(gap.observe(PingSample::local_error, 270010) == PingChange::unknown);
    assert(gap.state() == PingState::unknown);
    std::puts("Ping policy: PASS (36 assertions; no network traffic)");
}
