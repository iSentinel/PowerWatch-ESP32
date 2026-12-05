#include "resource_probe.hpp"
#include <cassert>
#include <cstdio>

namespace {
std::int64_t first=1000,last=1100;
unsigned ticks=0,calls=0;
std::array<std::uint64_t,6> counters{50000,40000,30000,100000,90000,1024};
constexpr auto internal=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
constexpr auto external=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
powerwatch::ResourceProbe read() {
    ticks=calls=0;
    return powerwatch::read_resources();
}
void invalid() {
    const auto r=read();
    assert(!r.available && !r.internal_free && !r.internal_min &&
           !r.internal_largest && !r.psram_free && !r.psram_largest &&
           !r.main_stack_min && !r.capture_us);
}
}
std::int64_t esp_timer_get_time() {
    assert(ticks<2);
    return ticks++?last:first;
}
std::size_t heap_caps_get_free_size(std::uint32_t caps) {
    assert(ticks==1);
    if (caps==internal) { assert(calls++==0); return counters[0]; }
    assert(caps==external && calls++==3); return counters[3];
}
std::size_t heap_caps_get_minimum_free_size(std::uint32_t caps) {
    assert(ticks==1 && caps==internal && calls++==1); return counters[1];
}
std::size_t heap_caps_get_largest_free_block(std::uint32_t caps) {
    assert(ticks==1);
    if (caps==internal) { assert(calls++==2); return counters[2]; }
    assert(caps==external && calls++==4); return counters[4];
}
std::uint32_t uxTaskGetStackHighWaterMark(void* task) {
    assert(!task && ticks==1 && calls++==5); return counters[5];
}
int main() {
    auto r=read();
    assert(r.available && r.capture_us==100 && r.internal_free==50000 &&
           r.internal_min==40000 && r.internal_largest==30000 &&
           r.psram_free==100000 && r.psram_largest==90000 && r.main_stack_min==1024);
    assert(calls==6 && ticks==2);
    last=11000; assert(read().available);
    last=11001; invalid();
    last=999; invalid();
    first=-1; invalid(); assert(!calls && ticks==1);
    first=1000; last=1100;
    const auto saved=counters;
    for (auto i:{1,2,4}) {
        counters=saved; counters[i]=counters[i==4?3:0]+1; invalid();
    }
    counters={0,0,0,0,0,0}; assert(read().available);
    counters=saved;
    if constexpr (sizeof(std::size_t)>4) {
        counters[0]=0x100000000ULL; invalid();
    }
    counters=saved;
    first=std::numeric_limits<std::int64_t>::max()-10000;
    last=std::numeric_limits<std::int64_t>::max();
    assert(read().available);
    std::puts("Resource probe: PASS (SDK counters, bounds, capture span, clock regression)");
}
