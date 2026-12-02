#include "history_collector.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
using Result=CollectionResult;
BoundMeasurement reading(std::uint64_t now,std::uint64_t at) {
    BoundMeasurement b{};
    b.target=meter;
    b.snapshot.published_ms=now;
    b.snapshot.observation={{{{230,true},{220,true},{0,true}}},at,true};
    return b;
}
void cadence() {
    HistoryCollector owner(meter,7,true);
    HistoryWindow window{};
    assert(owner.step(reading(5000,4500),5000,true)==Result::measured);
    for (std::uint64_t now=5100;now<10000;now+=100)
        assert(owner.step(reading(now,4500),now,true)==Result::idle);
    assert(owner.step(reading(10000,4500),10000,true)==Result::skipped);
    assert(owner.size()==1);
    assert(owner.step(reading(15000,14900),15000,false)==Result::missing);
    assert(owner.step(reading(20000,14900),20000,true)==Result::skipped);
    assert(owner.step(reading(25000,24900),25000,true)==Result::measured);
    assert(owner.snapshot(25000,window) && window.count==3);
    HistoryProjection projection{};
    assert(project_history(window.points.data(),window.count,meter,7,25000,15000,15,
                           projection));
    assert(projection.samples[0][2]==0 && projection.samples[1][0]==missing_voltage &&
           projection.samples[2][0]==2300);
    assert(owner.step({},100000,false)==Result::missing);
    assert(owner.size()==4);
    assert(owner.step({},100001,false)==Result::idle);
    assert(owner.step({},105000,false)==Result::missing);
    assert(owner.size()==5);
}
void admission_and_clock() {
    HistoryWindow window{};
    HistoryCollector disabled(meter,7);
    assert(disabled.step(reading(5000,4500),5000,true)==Result::disabled);
    assert(!disabled.snapshot(5000,window) && window.count==0);
    HistoryCollector invalid(meter,0,true);
    assert(invalid.step({},0,false)==Result::disabled);
    HistoryCollector owner(meter,7,true);
    assert(owner.step({},0,false)==Result::missing);
    auto wrong=reading(5000,4500);
    wrong.target[3]=24;
    assert(owner.step(wrong,5000,true)==Result::missing);
    assert(owner.snapshot(5000,window) && window.count==2);
    assert(!window.points[0].received && !window.points[1].received);
    assert(owner.step({},4999,false)==Result::clock_fault);
    assert(owner.locked() && !owner.snapshot(6000,window) && window.count==0);
    assert(owner.step({},10000,false)==Result::clock_fault);
    HistoryCollector observer(meter,7,true);
    assert(observer.step({},5000,false)==Result::missing);
    assert(!observer.snapshot(6000,window));
    assert(observer.step({},5999,false)==Result::clock_fault);
    HistoryProjection direct{};
    assert(!observer.project(7000,15000,5,direct));
    HistoryCollector fresh(meter,7,true);
    assert(fresh.step(reading(5000,4500),5000,true)==Result::measured);
    assert(fresh.step(reading(10000,9500),10000,true)==Result::measured);
    assert(fresh.project(10000,15000,5,direct) && direct.count==2);
    assert(!fresh.project(9999,15000,5,direct) && direct.count==0 && fresh.locked());

}
void lazy_capture_gate() {
    HistoryCollector owner(meter,7,true);
    assert(owner.ready(5000));
    assert(owner.ready(5001));
    assert(owner.step(reading(5002,4500),5002,true)==Result::measured);
    for (std::uint64_t now=5002;now<10002;++now)
        assert(!owner.ready(now));
    assert(owner.ready(10002));
    assert(owner.step(reading(10003,10000),10003,true)==Result::measured);
    assert(owner.size()==2);
    assert(!owner.ready(10002) && owner.locked());
    assert(!owner.ready(20000));
    HistoryCollector disabled(meter,7);
    assert(!disabled.ready(0) && !disabled.locked());
}
void upper_bound() {
    HistoryCollector owner(meter,7,true);
    const auto max=std::numeric_limits<std::uint64_t>::max();
    assert(owner.step({},max-5000,false)==Result::missing);
    assert(owner.step({},max,false)==Result::missing);
    assert(owner.step({},max,false)==Result::idle);
    assert(owner.size()==2);
}
}
extern "C" bool pw_history_qa();
int main() {
    cadence(); admission_and_clock(); upper_bound(); lazy_capture_gate();
    assert(pw_history_qa());
    assert(!pw_history_qa());
    std::puts("History collection scheduler: PASS (cadence, duplicate, gap, scope, clock, overflow)");
}
