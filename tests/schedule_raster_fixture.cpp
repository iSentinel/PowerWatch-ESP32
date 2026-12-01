#include "schedule_raster.hpp"
#include "../components/board_geek/monitor_band.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::geek;
using namespace powerwatch::schedule;
namespace {
constexpr std::int64_t t=1796083200;
constexpr Scope scope{Provider::dtek,1};
void emit(const ScheduleScreen& m,const char* path) {
    auto* file=std::fopen(path,"wb");
    assert(file);
    std::array<std::uint16_t,monitor_width*monitor_band_rows+2> band{};
    for(int y=0;y<monitor_height;y+=monitor_band_rows) {
        band.fill(0xa55a);
        assert(render_schedule_band(m,y,monitor_band_rows,band.data()+1,band.size()-2));
        assert(band.front()==0xa55a && band.back()==0xa55a);
        for(std::size_t i=1;i+1<band.size();++i) {
            const std::uint8_t bytes[]{static_cast<std::uint8_t>(band[i]>>8),
                static_cast<std::uint8_t>(band[i])};
            assert(std::fwrite(bytes,1,2,file)==2);
        }
    }
    assert(std::fclose(file)==0);
    band.fill(0xa55a);
    assert(!render_schedule_band(m,-1,8,band.data(),band.size()));
    assert(!render_schedule_band(m,239,2,band.data(),band.size()));
    assert(!render_schedule_band(m,0,9,band.data(),band.size()));
    assert(!render_schedule_band(m,0,8,band.data(),10));
    for(auto v:band) assert(v==0xa55a);
}
}
int main(int argc,char** argv) {
    assert(argc==4);
    for(auto c:std::u32string_view(U"ГРАФІК YASNO ДТЕК ЗА Є СВІТЛО НЕМАЄ МОЖЛИВЕ ВІДКЛЮЧЕННЯ ЕКСТРЕНІ НЕВІДОМО ДАНИХ КІНЕЦЬ ІНТЕРВАЛУ НАСТУПНІ 24 ГОД НІ ЗМІШ. +-:0123456789")) {
        if(c!=U' ') assert(detail::glyph(c)!=detail::Glyph{});
    }
    const Interval slots[]{{t,t+1800,Slot::scheduled_on},{t+1800,t+2700,Slot::scheduled_off},
        {t+2700,t+3600,Slot::possible_off},{t+3600,t+5400,Slot::scheduled_off},
        {t+5400,t+7200,Slot::possible_off}};
    Feed f{scope,Mode::scheduled,t-1,t,t+86400,slots,5};
    ScheduleCache cache(scope);
    assert(cache.replace(f,{t,1000,true},true)==Update::accepted);
    const auto m=schedule_screen(cache,{t,1000,true});
    assert(m.status==DisplayStatus::planned_on && m.slots[1]==Bucket::mixed);
    emit(m,argv[1]);
    const auto expired=schedule_screen(cache,{t+901,902000,true});
    assert(expired.status==DisplayStatus::unavailable && !expired.interval_end[0]);
    emit(expired,argv[2]);
    f.mode=Mode::emergency; f.published=t; f.count=0; f.intervals=nullptr;
    assert(cache.replace(f,{t+902,903000,true},true)==Update::accepted);
    const auto emergency=schedule_screen(cache,{t+902,903000,true});
    assert(emergency.status==DisplayStatus::emergency && !emergency.interval_end[0]);
    emit(emergency,argv[3]);
    std::puts("Schedule raster: PASS (30 bands, guards, stale, emergency)");
}
