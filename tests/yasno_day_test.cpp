#include "yasno_day.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
namespace {
constexpr Scope scope{Provider::yasno,7};
std::int64_t utc(KyivLocal d) {
    std::int64_t t=0; assert(kyiv_to_utc(d,t)); return t;
}
void normal() {
    constexpr KyivLocal start{2026,12,1},end{2026,12,2};
    const auto t=utc(start);
    YasnoMinutes slots[]{{0,60,YasnoSlot::not_planned},
        {60,180,YasnoSlot::definite},{240,1440,YasnoSlot::unknown}};
    YasnoDay day{scope,YasnoStatus::applies,start,end,t-1,slots,3};
    Schedule out{};
    assert(normalize_yasno_day(day,scope,{t,0,true},out));
    assert(out.count==3 && out.valid_until==t+86400);
    assert(out.intervals[0].slot==Slot::scheduled_on);
    assert(out.intervals[1].slot==Slot::scheduled_off);
    assert(out.intervals[2].slot==Slot::unknown && out.intervals[2].end==t+86400);
    day.status=YasnoStatus::waiting;
    assert(!normalize_yasno_day(day,scope,{t,0,true},out) && !out.count);
    day.status=YasnoStatus::emergency;
    assert(normalize_yasno_day(day,scope,{t,0,true},out));
    assert(out.mode==Mode::emergency && !out.count);
    day.status=YasnoStatus::applies;
    assert(!normalize_yasno_day(day,{Provider::dtek,7},{t,0,true},out));
    assert(!normalize_yasno_day(day,{Provider::yasno,8},{t,0,true},out));
    slots[1].begin=59;
    assert(!normalize_yasno_day(day,scope,{t,0,true},out));
    slots[1].begin=60; slots[2].end=1441;
    assert(!normalize_yasno_day(day,scope,{t,0,true},out));
    slots[2].end=1440; slots[2].kind=static_cast<YasnoSlot>(255);
    assert(!normalize_yasno_day(day,scope,{t,0,true},out));
}
void transition() {
    for(unsigned month:{3U,10U}) {
        const unsigned n=month==3?29:25;
        const KyivLocal start{2026,month,n},end{2026,month,n+1};
        const auto t=utc(start);
        const YasnoMinutes slot{0,1440,YasnoSlot::definite};
        YasnoDay day{scope,YasnoStatus::applies,start,end,t-1,&slot,1};
        Schedule out{};
        assert(!normalize_yasno_day(day,scope,{t,0,true},out));
        day.status=YasnoStatus::emergency;
        assert(normalize_yasno_day(day,scope,{t,0,true},out));
        assert(out.valid_until-out.valid_from==(month==3?23:25)*3600 && !out.count);
    }
}
}
int main() {
    normal(); transition();
    std::puts("YASNO typed day: PASS (scope, minutes, waiting, emergency, DST rejection)");
}
