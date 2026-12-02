#include "time_capture.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
namespace {
constexpr std::int64_t epoch=1796083200;
bool sample(std::int64_t before,std::int64_t after,std::int64_t utc,
            TimeReading& out) {
    unsigned calls=0,wall_reads=0;
    const bool ok=capture_time_reading(
        [&] { return calls++==0?before:after; },
        [&] { assert(calls==1); ++wall_reads; return utc; },out);
    assert(calls==(before<0?1U:2U));
    assert(wall_reads==(before<0?0U:1U));
    return ok;
}
void boundaries() {
    TimeReading out{};
    assert(sample(1000000,1010000,epoch,out));
    assert(out.epoch==epoch && out.monotonic_ms==1005);
    assert(sample(999,1001,ClockPolicy::earliest,out) && out.monotonic_ms==1);
    const auto max=std::numeric_limits<std::int64_t>::max();
    assert(sample(max-10000,max,ClockPolicy::latest-1,out));
    assert(out.monotonic_ms==static_cast<std::uint64_t>((max-5000)/1000));
    assert(!sample(1000000,1010001,epoch,out) && !out.epoch && !out.monotonic_ms);
    assert(!sample(1,0,epoch,out));
    assert(!sample(-1,0,epoch,out));
    assert(!sample(1,-1,epoch,out));
    assert(!sample(0,max,epoch,out));
    assert(!sample(0,0,-1,out));
    assert(!sample(0,0,ClockPolicy::earliest-1,out));
    assert(!sample(0,0,ClockPolicy::latest,out));
}
}
int main() {
    boundaries();
    std::puts("Local clock capture: PASS (bracket, range, delay, regression, overflow)");
}
