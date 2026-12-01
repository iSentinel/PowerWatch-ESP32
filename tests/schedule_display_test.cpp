#include "schedule_display.hpp"
#include "kyiv_time.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
using namespace powerwatch::schedule;
namespace {
constexpr Scope scope{Provider::yasno,7};
std::int64_t utc(KyivLocal local) {
    std::int64_t epoch=0;
    assert(kyiv_to_utc(local,epoch));
    return epoch;
}
void display() {
    const auto t=utc({2026,10,25,3,29,0,180});
    const auto first_end=utc({2026,10,25,3,30,0,180});
    const auto second_end=utc({2026,10,25,3,30,0,120});
    const Interval intervals[]{{t,first_end,Slot::scheduled_on},
        {first_end,first_end+60,Slot::scheduled_off},
        {first_end+120,second_end,Slot::possible_off}};
    Feed f{scope,Mode::scheduled,t-1,t,second_end,intervals,3};
    ScheduleCache cache(scope);
    assert(schedule_display(cache,{t,1000,true}).status==DisplayStatus::unavailable);
    assert(cache.replace(f,{t,1000,true},true)==Update::accepted);
    auto v=schedule_display(cache,{t,1000,true});
    assert(v.status==DisplayStatus::planned_on && v.source=="YASNO");
    assert(v.label=="ЗА ГРАФІКОМ Є СВІТЛО");
    assert(std::strcmp(v.interval_end.data(),"25.10.2026 03:30:00 +03:00")==0);
    v=schedule_display(cache,{first_end,61000,true});
    assert(v.status==DisplayStatus::planned_off);
    v=schedule_display(cache,{first_end+60,121000,true});
    assert(v.status==DisplayStatus::gap && !v.interval_end[0]);
    v=schedule_display(cache,{first_end+120,181000,true});
    assert(v.status==DisplayStatus::possible_off);
    assert(std::strcmp(v.interval_end.data(),"25.10.2026 03:30:00 +02:00")==0);
    v=schedule_display(cache,{t+901,902000,true});
    assert(v.status==DisplayStatus::unavailable && !v.interval_end[0]);
    f.mode=Mode::emergency; f.count=0; f.intervals=nullptr; f.published=t;
    assert(cache.replace(f,{t+902,903000,true},true)==Update::accepted);
    v=schedule_display(cache,{t+903,904000,true});
    assert(v.status==DisplayStatus::emergency && !v.interval_end[0]);
}
void bounds() {
    KyivLocal local{};
    assert(!utc_to_kyiv(std::numeric_limits<std::int64_t>::min(),local));
    assert(!utc_to_kyiv(std::numeric_limits<std::int64_t>::max(),local));
    assert(utc_to_kyiv(utc({2026,1,1}),local) && local.day==1 && local.year==2026);
    assert(utc_to_kyiv(utc({2027,12,31,23,59,59}),local) && local.day==31);
    assert(!utc_to_kyiv(utc({2027,12,31,23,59,59})+1,local));
}
}
int main() {
    display(); bounds();
    std::puts("Schedule display: PASS (UA status, gap, fold offsets, expiry, emergency)");
}
