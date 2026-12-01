#include "local_schedule.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
namespace {
constexpr Scope scope{Provider::dtek,1};
std::int64_t utc(KyivLocal local) {
    std::int64_t result=0;
    assert(kyiv_to_utc(local,result));
    return result;
}
void day_length() {
    for(unsigned month:{3U,10U}) {
        const unsigned day=month==3?29:25;
        const KyivLocal start{2026,month,day},end{2026,month,day+1};
        const auto epoch=utc(start);
        LocalInterval intervals[]{{start,end,Slot::scheduled_off}};
        LocalFeed feed{scope,Mode::scheduled,epoch-1,start,end,intervals,1};
        Schedule s{};
        assert(normalize_local(feed,scope,{epoch,1000,true},s));
        assert(s.valid_until-s.valid_from==(month==3?23:25)*3600);
        assert(project(s,scope,{epoch,1000,true}).slot==Slot::scheduled_off);
    }
}
void fold_and_gaps() {
    constexpr KyivLocal start{2026,10,25},end{2026,10,26};
    const auto epoch=utc(start);
    LocalInterval intervals[]{
        {{2026,10,25,2,30,0,180},{2026,10,25,3,30,0,180},Slot::scheduled_on},
        {{2026,10,25,3,30,0,120},{2026,10,25,4,30,0,120},Slot::scheduled_off}
    };
    LocalFeed f{scope,Mode::scheduled,epoch-1,start,end,intervals,2};
    Schedule s{};
    assert(normalize_local(f,scope,{epoch,1000,true},s));
    assert(s.intervals[1].begin-s.intervals[0].end==3600);
    intervals[1].begin.offset_minutes=0;
    assert(!normalize_local(f,scope,{epoch,1000,true},s) && !s.count);
    intervals[1].begin.offset_minutes=120;
    intervals[1].end={2026,10,25,24};
    assert(!normalize_local(f,scope,{epoch,1000,true},s));
    intervals[1].end={2026,10,25,4,30,0,120};
    intervals[1].begin={2026,10,25,3,0,0,180};
    assert(!normalize_local(f,scope,{epoch,1000,true},s));
    assert(!normalize_local(f,{Provider::yasno,1},{epoch,1000,true},s));
}
}
int main() {
    day_length(); fold_and_gaps();
    std::puts("Local schedule normalization: PASS (23/25-hour days, fold gap, overlap, scope)");
}
