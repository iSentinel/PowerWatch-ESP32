#include "history_projection.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
using namespace powerwatch::graphics;
int main() {
    const IPv4 meter{192,168,1,23};
    HistoryPoint points[]={
        {meter,7,1001,{{{230.04F,true},{0,false},{0,true}}},true},
        {meter,7,6001,{},false},
        {meter,7,11001,{{{231.06F,true},{220,true},{240,true}}},true},
    };
    HistoryProjection out{};
    const auto project=[&](std::uint64_t now=11001,std::uint32_t gap=5) {
        return project_history(points,3,meter,7,now,15000,gap,out);
    };
    assert(project());
    assert(out.count==3 && out.elapsed[0]==0 && out.elapsed[1]==5 && out.elapsed[2]==10);
    assert(out.samples[0][0]==2300 && out.samples[0][1]==missing_voltage &&
           out.samples[0][2]==0 && out.samples[1][0]==missing_voltage &&
           out.samples[2][0]==2311);
    assert(valid_voltage_report(out.view()));
    assert(project(26001));
    assert(!project(26002) && out.count==0);
    assert(!project(11000));
    points[1].boot=8; assert(!project()); points[1].boot=7;
    points[1].meter[3]=24; assert(!project()); points[1].meter=meter;
    points[1].phases[0]={230,true}; assert(!project()); points[1].phases[0]={};
    points[0].phases[0].volts=std::numeric_limits<float>::quiet_NaN();
    assert(!project()); points[0].phases[0].volts=230;
    points[0].phases[0].volts=-1; assert(!project()); points[0].phases[0].volts=230;
    points[0].phases[0].volts=401; assert(!project()); points[0].phases[0].volts=230;
    points[1].at_ms=1500; assert(!project()); points[1].at_ms=6001;
    points[2].at_ms=11002; assert(!project(11002)); points[2].at_ms=11001;
    points[2].at_ms=12001; assert(project(12001)); points[2].at_ms=11001;
    assert(!project(11001,0));
    assert(!project_history(points,1,meter,7,11001,15000,5,out));
    assert(!project_history(points,3,meter,0,11001,15000,5,out));
    assert(!project_history(points,3,meter,7,11001,15001,5,out));
    std::puts("Bounded history projection: PASS (scope, freshness, gap, missing, numeric bounds)");
}
