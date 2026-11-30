#include "measurement_runtime.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
Observation reading(float a, float b, float c, std::uint64_t now) {
    return {{{{a,true},{b,true},{c,true}}},now,true};
}
int main() {
    MeasurementRuntime runtime;
    assert(!runtime.begin(0,false));
    assert(runtime.begin(1,true));
    assert(!runtime.begin(2,true));
    assert(runtime.finish(reading(230,231,229,1),true,true,2,true).change == SupplyChange::none);
    assert(!runtime.begin(5001,true));
    assert(runtime.begin(5002,true));
    runtime.finish(reading(230,231,229,5002),true,true,5003,true);
    assert(runtime.begin(10003,true));
    auto event = runtime.finish(reading(230,231,229,10003),true,true,10004,true);
    assert(event.change == SupplyChange::baseline);
    auto snap = runtime.snapshot(10004);
    assert(fresh_measurement(snap,10004,true).state == MainsState::present);
    assert(fresh_measurement(snap,14005,true).state == MainsState::unknown);
    assert(fresh_measurement(snap,10004,false).state == MainsState::unknown);
    assert(runtime.begin(15004,true));
    event = runtime.finish({},false,true,15005,true);
    assert(event.change == SupplyChange::unknown);
    assert(!runtime.snapshot(15005).observation.received);
    assert(runtime.begin(20005,true));
    runtime.finish(reading(0,0,0,20005),true,true,23005,true);
    assert(!runtime.snapshot(23005).observation.received);
    assert(runtime.begin(28005,true));
    runtime.finish(reading(0,0,0,28004),true,true,28006,true);
    assert(!runtime.snapshot(28006).observation.received);
    assert(runtime.begin(33006,true));
    runtime.finish(reading(0,0,0,33006),true,false,33007,true);
    assert(runtime.locked());
    assert(!runtime.begin(99999,true));
    assert(fresh_measurement(runtime.snapshot(33007),33007,true).state == MainsState::unknown);
    std::puts("Shelly measurement runtime: PASS (cadence, baseline, freshness, ownership)");
}
