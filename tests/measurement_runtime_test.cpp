#include "measurement_runtime.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
Observation reading(float a, float b, float c, std::uint64_t now) {
    return {{{{a,true},{b,true},{c,true}}},now,true};
}
void rollback(bool during_request) {
    MeasurementRuntime runtime;
    for (auto t : {1ULL,5002ULL,10003ULL}) {
        assert(runtime.begin(t,true));
        runtime.finish(reading(230,231,229,t),true,true,t+1,true);
    }
    auto snap=runtime.snapshot(10004);
    assert(snap.state==MainsState::present && snap.last_event.sequence==1);
    auto malformed=snap;
    malformed.observation.observed_ms=10005;
    assert(!fresh_measurement(malformed,10005,true).observation.received);
    assert(runtime.snapshot(10003).locked);
    assert(!runtime.snapshot(10003).observation.received);
    if (during_request) {
        assert(runtime.begin(15004,true));
        const auto event=runtime.finish(reading(230,230,230,15003),true,true,15003,true);
        assert(event.change==SupplyChange::unknown && event.continuity_lost);
    } else {
        assert(!runtime.begin(10003,true));
    }
    assert(runtime.locked());
    snap=runtime.snapshot(16000);
    assert(snap.locked && !snap.observation.received && snap.state==MainsState::unknown);
    assert(snap.last_event.sequence==2 && snap.last_event.event.continuity_lost);
    assert(snap.last_event.event.change==SupplyChange::unknown);
    assert(!runtime.begin(99999,true));
    assert(runtime.finish({},false,true,100000,true).change==SupplyChange::none);
    assert(runtime.snapshot(100000).last_event.sequence==2);
}

void invalid_voltage_continuity() {
    MeasurementRuntime runtime;
    for (auto t : {1ULL,5002ULL,10003ULL}) {
        assert(runtime.begin(t,true));
        runtime.finish(reading(401,230,230,t),true,true,t+1,true);
    }
    auto snap=runtime.snapshot(10004);
    assert(snap.state==MainsState::unknown && snap.last_event.sequence==0);
    for (auto t : {15004ULL,20005ULL,25006ULL}) {
        assert(runtime.begin(t,true));
        runtime.finish(reading(230,230,230,t),true,true,t+1,true);
    }
    snap=runtime.snapshot(25007);
    assert(snap.state==MainsState::present && snap.last_event.sequence==1);
    assert(runtime.begin(30007,true));
    const auto event=runtime.finish(reading(401,230,230,30007),true,true,30008,true);
    assert(event.change==SupplyChange::unknown && event.continuity_lost);
    assert(runtime.snapshot(30008).state==MainsState::unknown);
}

int main() {
    invalid_voltage_continuity();
    rollback(false); rollback(true);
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
    MeasurementRuntime events;
    for (const auto t : {1ULL,5002ULL,10003ULL}) {
        assert(events.begin(t,true));
        events.finish(reading(230,230,230,t),true,true,t+1,true);
    }
    auto last = events.snapshot(10004).last_event;
    assert(last.sequence==1 && last.event.change==SupplyChange::baseline);
    assert(!events.begin(10005,false));
    last=events.snapshot(10005).last_event;
    assert(last.sequence==2 && last.event.change==SupplyChange::unknown);
    assert(last.event.continuity_lost);
    assert(!events.begin(10006,false));
    assert(events.snapshot(10006).last_event.sequence==2);
    for (const auto t : {15004ULL,20005ULL,25006ULL}) {
        assert(events.begin(t,true));
        events.finish(reading(0,0,0,t),true,true,t+1,true);
    }
    last=events.snapshot(25007).last_event;
    assert(last.sequence==3 && last.event.change==SupplyChange::baseline);
    assert(last.event.current==MainsState::absent && last.event.continuity_lost);
    assert(events.begin(40007,true));
    auto expired=events.snapshot(40007);
    assert(expired.last_event.sequence==4);
    assert(expired.last_event.event.change==SupplyChange::unknown);
    assert(!expired.observation.received);
    events.finish(reading(230,230,230,40007),true,true,40008,true);
    assert(events.snapshot(40008).last_event.sequence==4);
    std::puts("Shelly measurement runtime: PASS (cadence, baseline, freshness, ownership, event publication)");
}
