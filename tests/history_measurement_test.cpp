#include "history_measurement.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
using namespace powerwatch::graphics;
int main() {
    constexpr IPv4 meter{192,168,1,23};
    BoundMeasurement input{};
    input.target=meter;
    auto& s=input.snapshot;
    s.published_ms=5000;
    s.observation={{{{230,true},{0,false},{0,true}}},4500,true};
    HistoryPoint p{};
    auto capture=[&](std::uint64_t now=5000,bool admitted=true) {
        return history_point(input,meter,7,now,admitted,p);
    };
    HistoryRing ring(meter,7);
    assert(capture() && p.at_ms==4500 && p.received);
    assert(ring.append(p,5000));
    s.published_ms=5500;
    assert(capture(5500) && p.at_ms==4500);
    assert(!ring.append(p,5500) && ring.size()==1);
    assert(!capture(5499) && p.boot==0);
    assert(!capture(9501));
    assert(!capture(5500,false));
    s.locked=true; assert(!capture(5500)); s.locked=false;
    input.target[3]=24; assert(!capture(5500)); input.target=meter;
    s.observation.observed_ms=5501; assert(!capture(5500));
    s.observation.observed_ms=4500;
    s.published_ms=20000; assert(!capture(20000)); s.published_ms=5500;
    s.observation.phases[0].volts=std::numeric_limits<float>::infinity();
    assert(!capture(5500));
    s.observation.phases[0].volts=230;
    s.observation.received=false;
    assert(!capture(5500));
    s.observation={};
    s.published_ms=10000;
    assert(capture(10000) && !p.received && p.at_ms==10000);
    assert(ring.append(p,10000));
    s.observation={{{{231,true},{220,true},{0,true}}},14900,true};
    s.published_ms=15000;
    assert(capture(15000) && ring.append(p,15000));
    HistoryWindow window{};
    HistoryProjection model{};
    assert(ring.snapshot(15000,window));
    assert(project_history(window.points.data(),window.count,meter,7,15000,15000,6,model));
    assert(model.count==3 && model.samples[0][2]==0 &&
           model.samples[1][0]==missing_voltage && model.samples[2][0]==2310);
    s.published_ms=0; assert(!capture(15000));
    std::puts("Shelly history snapshot adapter: PASS (observation identity, missing, freshness)");
}
