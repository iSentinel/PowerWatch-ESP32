#include "yasno_batch.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
namespace {
constexpr Scope scope{Provider::yasno,7};
constexpr KyivLocal d1{2026,12,1},d2{2026,12,2},d3{2026,12,3},d4{2026,12,4};
constexpr YasnoMinutes on{0,1440,YasnoSlot::not_planned};
constexpr YasnoMinutes off{0,1440,YasnoSlot::definite};
std::int64_t utc(KyivLocal d) {
    std::int64_t t=0;
    assert(kyiv_to_utc(d,t));
    return t;
}
struct Fixture {
    std::int64_t t=utc(d2)-60;
    YasnoDay days[3]{{scope,YasnoStatus::applies,d1,d2,t-20,&on,1},
        {scope,YasnoStatus::applies,d2,d3,t-20,&off,1},
        {scope,YasnoStatus::applies,d3,d4,t-20,&on,1}};
    Clock at(unsigned n) const { return {t+n,1000+n*1000ULL,true}; }
};
void rollover() {
    Fixture f;
    ScheduleCache cache(scope);
    assert(replace_yasno_batch(cache,f.days,3,f.at(0),true)==Update::accepted);
    assert(cache.view(f.at(59)).slot==Slot::scheduled_on);
    assert(cache.timeline(f.at(59)).slots[0]==Bucket::mixed);
    assert(cache.view(f.at(60)).slot==Slot::scheduled_off);
    assert(cache.timeline(f.at(60)).slots[0]==Bucket::planned_off);
    assert(cache.timeline(f.at(60)).slots[47]==Bucket::planned_off);
    assert(cache.view(f.at(901)).mode==Mode::unknown);
}
void invalid_batch() {
    for(unsigned fault=0;fault<9;++fault) {
        Fixture f; Schedule out{};
        assert(normalize_yasno_batch(f.days,3,scope,f.at(0),out));
        unsigned count=3;
        if(fault==0) f.days[1].published--;
        if(fault==1) f.days[1].scope.location++;
        if(fault==2) f.days[1].status=YasnoStatus::waiting;
        if(fault==3) f.days[1].status=YasnoStatus::emergency;
        if(fault==4) f.days[0].status=YasnoStatus::emergency;
        if(fault==5) f.days[1]=f.days[2];
        if(fault==6) f.days[1]=f.days[0];
        if(fault==7) count=4;
        if(fault==8) count=0;
        assert(!normalize_yasno_batch(f.days,count,scope,f.at(0),out));
        assert(out.mode==Mode::unknown && !out.count);
    }
    Fixture f; Schedule out{};
    assert(!normalize_yasno_batch(f.days+1,2,scope,f.at(0),out));
    std::array<YasnoMinutes,max_intervals> many{};
    for(unsigned i=0;i<many.size();++i) many[i]={i,i+1,YasnoSlot::definite};
    f.days[0].slots=many.data(); f.days[0].count=many.size();
    assert(!normalize_yasno_batch(f.days,2,scope,f.at(0),out));
}
void cache_policy() {
    Fixture f; ScheduleCache cache(scope);
    assert(replace_yasno_batch(cache,f.days,2,f.at(0),true)==Update::accepted);
    assert(replace_yasno_batch(cache,f.days,2,f.at(1),false)==Update::rejected);
    assert(cache.view(f.at(2)).mode==Mode::unknown);
    assert(replace_yasno_batch(cache,f.days,2,f.at(3),true)==Update::accepted);
    f.days[1].slots=&on;
    assert(replace_yasno_batch(cache,f.days,2,f.at(4),true)==Update::conflict);
    assert(cache.view(f.at(5)).mode==Mode::unknown);
    f.days[1].slots=&off;
    assert(replace_yasno_batch(cache,f.days,2,f.at(6),true)==Update::conflict);
    for(auto& d:f.days) ++d.published;
    assert(replace_yasno_batch(cache,f.days,2,f.at(7),true)==Update::accepted);
    f.days[0].status=YasnoStatus::emergency; ++f.days[0].published;
    assert(replace_yasno_batch(cache,f.days,1,f.at(8),true)==Update::accepted);
    assert(cache.view(f.at(9)).mode==Mode::emergency);
    f.days[0].status=YasnoStatus::applies; --f.days[0].published;
    assert(replace_yasno_batch(cache,f.days,2,f.at(10),true)==Update::stale);
    assert(cache.view(f.at(11)).mode==Mode::unknown);
    assert(replace_yasno_batch(cache,nullptr,0,f.at(1),false)==Update::locked);
}
}
int main() {
    rollover(); invalid_batch(); cache_policy();
    std::puts("YASNO batch: PASS (midnight, scope, coherent revision, atomic rejection, cache)");
}
