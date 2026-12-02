#include "power_state.hpp"
#include <cassert>
#include <limits>
#include <cstdio>

using namespace powerwatch;
int main() {
    constexpr auto now = 10000U;
    constexpr auto age = 1000U;
    constexpr auto limit = 30.0F;
    Observation o{};
    assert(classify(o, now, age, limit) == MainsState::unknown);
    o = {{{{230, true}, {231, true}, {229, true}}}, now, true};
    assert(classify(o, now, age, limit) == MainsState::present);
    o.phases[0].volts = 0;
    assert(classify(o, now, age, limit) == MainsState::partial);
    o.phases[1].volts = 0;
    o.phases[2].volts = 0;
    assert(classify(o, now, age, limit) == MainsState::absent);
    o.phases[0].valid = false;
    assert(classify(o, now, age, limit) == MainsState::unknown);
    o.phases[0].valid = true;
    assert(classify(o, now + age + 1, age, limit) == MainsState::unknown);
    assert(classify(o, now - 1, age, limit) == MainsState::unknown);
    assert(classify(o, now + age, age, limit) == MainsState::absent);
    assert(classify(o, now, age, 0) == MainsState::unknown);
    o.phases[0].volts = std::numeric_limits<float>::quiet_NaN();
    assert(classify(o, now, age, limit) == MainsState::unknown);
    o.phases[0].volts = -1;
    assert(classify(o, now, age, limit) == MainsState::unknown);
    o.phases[0].volts = limit;
    assert(classify(o, now, age, limit) == MainsState::partial);
    o.phases[0].volts=400;
    assert(classify(o,now,age,limit)==MainsState::partial);
    o.phases[0].volts=400.01F;
    assert(classify(o,now,age,limit)==MainsState::unknown);
    o.phases[0].volts=230;
    assert(classify(o,now,age,401)==MainsState::unknown);
    assert(valid_voltage(400.0) && !valid_voltage(400.000001));
    assert(!valid_voltage(std::numeric_limits<double>::infinity()));
    std::puts("Mains-state: PASS (range, threshold, freshness, invalid values)");
}
