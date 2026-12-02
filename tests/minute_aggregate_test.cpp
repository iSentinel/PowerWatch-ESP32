#include "minute_aggregate.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
using Result=AggregateResult;
HistoryPoint point(std::uint64_t time,float volts=230) {
    return {meter,7,time,{{{volts,true},{0,true},{220,true}}},true};
}
void intervals() {
    MinuteAggregator a(meter,7);
    MinuteAggregate result{};
    assert(!a.current(result));
    assert(a.append(point(1000,230),result)==Result::accepted);
    assert(a.append(point(6000,400),result)==Result::accepted);
    auto missing=point(11000);
    missing.phases={}; missing.received=false;
    assert(a.append(missing,result)==Result::accepted);
    auto partial=point(16000,180);
    partial.phases[2].valid=false;
    assert(a.append(partial,result)==Result::accepted);
    assert(a.append(point(60000),result)==Result::closed);
    assert(result.start_ms==0 && result.points==4 && result.missing==1);
    const auto& p=result.phases[0];
    assert(p.minimum==1800 && p.maximum==4000 && p.sum==8100 && p.count==3);
    assert(result.phases[1].minimum==0 && result.phases[1].maximum==0 &&
           result.phases[1].count==3);
    assert(result.phases[2].count==2 && result.phases[2].sum==4400);
    assert(a.append(point(180000),result)==Result::closed);
    assert(result.start_ms==60000 && result.points==1);
    assert(a.current(result) && result.start_ms==180000 && result.points==1);
}
void bounds() {
    MinuteAggregator a(meter,7);
    MinuteAggregate result{};
    for (std::uint64_t i=0;i<60;++i)
        assert(a.append(point(i*1000,400),result)==Result::accepted);
    assert(a.append(point(60000),result)==Result::closed);
    assert(result.phases[0].count==60 && result.phases[0].sum==240000);
    auto bad=point(61000);
    bad.boot=8; assert(a.append(bad,result)==Result::rejected);
    bad=point(61000); bad.meter[3]=24; assert(a.append(bad,result)==Result::rejected);
    bad=point(61000,std::numeric_limits<float>::quiet_NaN());
    assert(a.append(bad,result)==Result::rejected);
    bad=point(61000); bad.received=false; assert(a.append(bad,result)==Result::rejected);
    assert(a.append(point(59999),result)==Result::rejected);
    assert(a.append(point(60999),result)==Result::rejected);
    assert(a.current(result) && result.points==1);
    MinuteAggregator end(meter,7);
    const auto max=std::numeric_limits<std::uint64_t>::max();
    assert(end.append(point(max-1000),result)==Result::accepted);
    assert(end.append(point(max),result)!=Result::rejected);
    assert(end.current(result) && result.start_ms==max-max%minute_ms);
}
}
int main() {
    intervals(); bounds();
    std::puts("Minute voltage aggregation: PASS (peaks, gaps, partial, scope, bounds)");
}
