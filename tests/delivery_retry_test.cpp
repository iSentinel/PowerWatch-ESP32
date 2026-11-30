#include "delivery_retry.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
int main() {
    DeliveryRetry gate;
    assert(gate.begin(0));
    assert(!gate.begin(1));
    assert(gate.finish(RetryResult::rate_limited,2,120));
    assert(gate.due()==120002);
    assert(!gate.begin(120001));
    assert(gate.begin(120002));
    assert(gate.finish(RetryResult::accepted,120003));
    assert(gate.due()==180003);
    assert(!gate.begin(180002));
    assert(gate.begin(180003));
    assert(gate.finish(RetryResult::rate_limited,180004,1));
    assert(gate.due()==240004);
    assert(gate.begin(240004));
    assert(gate.finish(RetryResult::rate_limited,240005));
    assert(gate.due()==300005);
    assert(gate.begin(300005));
    assert(gate.finish(RetryResult::rate_limited,300006,300));
    assert(gate.locked());
    assert(!gate.begin(1000000));
    DeliveryRetry ambiguous;
    assert(ambiguous.begin(1));
    assert(ambiguous.finish(RetryResult::uncertain,2));
    assert(ambiguous.locked() && !ambiguous.begin(999999));
    DeliveryRetry rollback;
    assert(rollback.begin(10));
    assert(!rollback.finish(RetryResult::accepted,9));
    assert(rollback.locked());
    DeliveryRetry overflow;
    assert(overflow.begin(1));
    assert(overflow.finish(RetryResult::rate_limited,2,
                           std::numeric_limits<std::uint64_t>::max()));
    assert(overflow.locked());
    assert(!overflow.begin(std::numeric_limits<std::uint64_t>::max()));
    DeliveryRetry rejected;
    assert(!rejected.finish(RetryResult::accepted,0));
    assert(rejected.begin(0));
    assert(rejected.finish(RetryResult::rejected,1));
    assert(rejected.locked());
    std::puts("Telegram retry gate: PASS");
}
