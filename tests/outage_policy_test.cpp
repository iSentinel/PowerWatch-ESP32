#include "outage_policy.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;

Observation reading(float a, float b, float c, std::uint64_t time) {
    return {{{{a, true}, {b, true}, {c, true}}}, time, true};
}

int main() {
    OutagePolicy p;
    auto sample = [&](float a, float b, float c, std::uint64_t t) {
        return p.observe(reading(a,b,c,t), t, 30);
    };
    assert(sample(230,230,230,0).change == SupplyChange::none);
    assert(sample(230,230,230,1).change == SupplyChange::none);
    assert(sample(230,230,230,1000).change == SupplyChange::none);
    auto event = sample(230,230,230,2000);
    assert(event.change == SupplyChange::baseline);
    assert(p.state() == MainsState::present);
    assert(sample(0,0,0,3000).change == SupplyChange::none);
    assert(sample(230,230,230,4000).change == SupplyChange::none);
    assert(sample(0,0,0,5000).change == SupplyChange::none);
    assert(sample(0,0,0,6000).change == SupplyChange::none);
    event = sample(0,0,0,7000);
    assert(event.change == SupplyChange::transition);
    assert(event.previous == MainsState::present && event.current == MainsState::absent);
    assert(sample(0,0,0,8000).change == SupplyChange::none);
    event = p.observe({}, 9000, 30);
    assert(event.change == SupplyChange::unknown && event.continuity_lost);
    assert(p.state() == MainsState::unknown);
    assert(sample(230,230,230,10000).change == SupplyChange::none);
    assert(sample(230,230,230,11000).change == SupplyChange::none);
    event = sample(230,230,230,12000);
    assert(event.change == SupplyChange::baseline && event.continuity_lost);
    assert(sample(0,230,230,13000).change == SupplyChange::none);
    assert(sample(0,230,230,14000).change == SupplyChange::none);
    event = sample(0,230,230,15000);
    assert(event.change == SupplyChange::transition && event.current == MainsState::partial);
    assert(p.tick(30000).change == SupplyChange::none);
    assert(p.tick(30001).change == SupplyChange::unknown);
    assert(sample(0,0,0,30002).change == SupplyChange::none);
    assert(sample(0,0,0,31002).change == SupplyChange::none);
    event = sample(0,0,0,32002);
    assert(event.change == SupplyChange::baseline && event.continuity_lost);
    assert(sample(230,230,230,32001).change == SupplyChange::none);
    assert(p.state() == MainsState::absent);
    assert(sample(230,230,230,48003).change == SupplyChange::unknown);
    assert(p.state() == MainsState::unknown);
    std::puts("Outage transition policy: PASS (debounce, gaps, unknown, baseline)");
}
