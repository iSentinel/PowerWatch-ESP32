#include "history_ring.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <cmath>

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
void compact_roundtrip() {
    HistoryRing ring(meter,7);
    auto first=point(1000);
    first.phases={{{230.125F,true},{-0.0F,true},{-19.75F,false}}};
    assert(ring.append(first,1000));
    auto second=point(2000);
    second.received=false;
    second.phases={{{1.125F,false},{2.25F,false},{3.5F,false}}};
    assert(ring.append(second,2000));
    HistoryWindow window{};
    assert(ring.snapshot(2000,window) && window.count==2);
    const HistoryPoint inputs[]={first,second};
    for (unsigned i=0;i<2;++i) {
        const auto& actual=window.points[i];
        const auto& expected=inputs[i];
        assert(actual.meter==expected.meter && actual.boot==expected.boot &&
               actual.at_ms==expected.at_ms && actual.received==expected.received);
        for (unsigned phase=0;phase<3;++phase) {
            assert(actual.phases[phase].volts==expected.phases[phase].volts);
            assert(actual.phases[phase].valid==expected.phases[phase].valid);
        }
    }
    assert(std::signbit(window.points[0].phases[1].volts));
    static_assert(sizeof(HistoryRing)<=4096);
}
void direct_projection() {
    HistoryRing ring(meter,7);
    HistoryProjection direct{}, reference{};
    HistoryWindow window{};
    assert(!ring.project(0,15000,5,direct) && direct.count==0);
    for (unsigned i=0;i<503;++i) {
        auto p=point(5000ULL*i+123);
        p.phases[0].volts=200.0F+static_cast<float>(i%100)/10;
        if (i%9==0) p.phases[1].valid=false;
        if (i%17==0) { p.received=false; p.phases={}; }
        assert(ring.append(p,p.at_ms));
        if (i<1) continue;
        assert(ring.snapshot(p.at_ms,window));
        assert(project_history(window.points.data(),window.count,meter,7,
                               p.at_ms,15000,5,reference));
        assert(ring.project(p.at_ms,15000,5,direct));
        assert(direct.samples==reference.samples && direct.elapsed==reference.elapsed &&
               direct.count==reference.count && direct.gap==reference.gap);
    }
    assert(!ring.project(5000ULL*502+123+15001,15000,5,direct));
    assert(direct.count==0 && direct.gap==0 && direct.samples==HistoryProjection{}.samples);
    HistoryRing gap_ring(meter,7);
    assert(gap_ring.append(point(1000),1000));
    assert(gap_ring.append(point(6001),6001));
    assert(!gap_ring.project(6001,15000,5,direct) && direct.count==0);
    assert(gap_ring.project(6001,15000,6,direct));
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
    capacity(); rejection(); horizon(); compact_roundtrip(); direct_projection();
    std::printf("History ring: PASS (capacity=%u, object=%zu, window=%zu bytes on host)\n",
                report_max_samples,sizeof(HistoryRing),sizeof(HistoryWindow));
}
