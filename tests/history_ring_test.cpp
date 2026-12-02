#include "history_ring.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
HistoryPoint point(std::uint64_t ms) {
    return {meter,7,ms,{{{230,true},{220,true},{0,true}}},true};
}
void capacity() {
    HistoryRing ring(meter,7);
    HistoryWindow window{};
    HistoryProjection projection{};
    assert(!ring.snapshot(0,window));
    for (unsigned i=0;i<500;++i)
        assert(ring.append(point(1000ULL*i),1000ULL*i));
    assert(ring.size()==120 && ring.snapshot(499000,window));
    assert(window.count==120 && window.points[0].at_ms==380000);
    for (unsigned i=0;i<window.count;++i)
        assert(window.points[i].at_ms==1000ULL*(380+i));
    assert(project_history(window.points.data(),window.count,meter,7,499000,15000,1,projection));
    assert(projection.count==120 && projection.elapsed[119]==119);
    assert(projection.samples[119][2]==0);
    assert(!ring.snapshot(498999,window) && window.count==0);
    assert(ring.snapshot(514000,window));
    assert(!ring.snapshot(514001,window) && window.count==0);
}
void rejection() {
    HistoryRing ring(meter,7);
    assert(ring.append(point(1000),1000));
    auto wrong=point(2000);
    wrong.boot=8; assert(!ring.append(wrong,2000));
    wrong=point(2000); wrong.meter[3]=24; assert(!ring.append(wrong,2000));
    wrong=point(2000); wrong.phases[0].volts=401; assert(!ring.append(wrong,2000));
    wrong.phases[0].volts=std::numeric_limits<float>::infinity();
    assert(!ring.append(wrong,2000));
    wrong=point(2000); wrong.received=false; assert(!ring.append(wrong,2000));
    assert(!ring.append(point(1000),2000));
    assert(!ring.append(point(1999),2000));
    assert(!ring.append(point(2001),2000));
    assert(!ring.append(point(2000),17001));
    assert(ring.size()==1);
    wrong=point(2000); wrong.received=false; wrong.phases={};
    assert(ring.append(wrong,2000));
    assert(!ring.append(point(3000),1999));
    assert(ring.append(point(3000),3000));
    HistoryWindow window{};
    HistoryProjection projection{};
    assert(ring.snapshot(3000,window));
    assert(project_history(window.points.data(),window.count,meter,7,3000,15000,1,projection));
    assert(projection.samples[1][0]==missing_voltage);
    assert(ring.size()==3);
}
void horizon() {
    HistoryRing ring(meter,7);
    constexpr auto span=std::uint64_t{report_max_duration_s}*1000;
    assert(ring.append(point(0),0));
    assert(ring.append(point(span),span));
    assert(ring.size()==2);
    assert(ring.append(point(span+1000),span+1000));
    HistoryWindow window{};
    assert(ring.snapshot(span+1000,window));
    assert(window.count==2 && window.points[0].at_ms==span);
    HistoryRing top(meter,7);
    const auto max=std::numeric_limits<std::uint64_t>::max();
    assert(top.append(point(max-1000),max-1000));
    assert(top.append(point(max),max));
    assert(top.snapshot(max,window));
    assert(window.points[1].at_ms==max);
}
}
int main() {
    capacity(); rejection(); horizon();
    std::printf("History ring: PASS (capacity=%u, object=%zu, window=%zu bytes on host)\n",
                report_max_samples,sizeof(HistoryRing),sizeof(HistoryWindow));
}
