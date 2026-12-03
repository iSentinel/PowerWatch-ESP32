#include "paired_ping.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
void rollback(bool active) {
    constexpr IPv4 meter{192,168,1,10}, router{192,168,1,1};
    using S=PingState;
    using P=PingSample;
    PairedPing pair(meter,router);
    for (auto t:{1ULL,21001ULL,42001ULL}) {
        assert(pair.begin(t,true));
        assert(pair.finish(P::timeout,P::reply,true,t+1000,true));
    }
    assert(pair.snapshot(43001).meter_state==S::unreachable);
    const auto earlier=pair.snapshot(43000);
    assert(earlier.locked && earlier.meter_state==S::unknown &&
           earlier.reference_state==S::unknown);
    if (active) {
        assert(pair.begin(63001,true));
        assert(!pair.finish(P::reply,P::reply,true,63000,true));
    } else {
        assert(!pair.begin(43000,true));
    }
    assert(pair.locked());
    const auto final=pair.snapshot(100000);
    assert(final.locked && final.meter_state==S::unknown &&
           final.reference_state==S::unknown);
    assert(!pair.begin(100001,true));
}

int main() {
    rollback(false); rollback(true);
    constexpr IPv4 meter{192,168,1,10}, router{192,168,1,1};
    using S=PingState;
    using P=PingSample;
    assert(pair_valid(meter,router));
    assert(!pair_valid(meter,meter));
    assert(!pair_valid(meter,{8,8,8,8}));
    PairedPing pair(meter,router);
    assert(!pair.begin(0,false));
    for (auto t : {1ULL,21001ULL,42001ULL}) {
        assert(pair.begin(t,true));
        assert(!pair.begin(t,true));
        assert(pair.finish(P::timeout,P::reply,true,t+1000,true));
    }
    auto s=pair.snapshot(43001);
    assert(s.meter==meter && s.reference==router);
    assert(s.meter_state==S::unreachable && s.reference_state==S::reachable);
    assert(fresh_pair(s,46002,true).meter_state==S::unknown);
    assert(fresh_pair(s,43001,false).reference_state==S::unknown);
    assert(!pair.begin(63000,true));
    assert(pair.begin(63001,true));
    assert(pair.finish(P::reply,P::reply,true,63002,true));
    assert(pair.snapshot(63002).meter_state==S::unknown);
    assert(pair.begin(83002,true));
    assert(pair.finish(P::timeout,P::local_error,true,83003,true));
    assert(pair.snapshot(83003).reference_state==S::unknown);
    assert(pair.begin(103003,true));
    assert(pair.finish(P::timeout,P::reply,true,106003,true));
    assert(pair.snapshot(106003).meter_state==S::unknown);
    assert(pair.begin(126003,true));
    assert(!pair.finish(P::reply,P::reply,false,126004,true));
    assert(pair.locked());
    assert(!pair.begin(200000,true));
    PairedPing invalid(meter,meter);
    assert(!invalid.begin(1,true));
    std::puts("Paired ping policy: PASS (distinct targets, cadence, contrary sample, stale, cleanup)");
}
