#include "schedule_report.hpp"
#include "report_font.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace powerwatch::graphics;
using namespace powerwatch::schedule;
namespace {
constexpr std::int64_t t=1796083200;
constexpr Scope scope{Provider::dtek,1};
bool file_sink(void* ctx,const std::uint8_t* bytes,std::size_t n) {
    return std::fwrite(bytes,1,n,static_cast<std::FILE*>(ctx))==n;
}
bool deny(void*,const std::uint8_t*,std::size_t) { return false; }
void emit(ScheduleCache& cache,Clock clock,const char* path) {
    auto* file=std::fopen(path,"wb");
    assert(file && schedule_report_png(cache,clock,file_sink,file));
    assert(std::ftell(file)==static_cast<long>(schedule_png_size));
    assert(std::fclose(file)==0);
}
}
int main(int argc,char** argv) {
    assert(argc==4);
    for(auto c:std::u32string_view(U"ГРАФІК ВІДКЛЮЧЕНЬ YASNO ДТЕК ЗА ГРАФІКОМ Є СВІТЛО НЕМАЄ МОЖЛИВЕ ЕКСТРЕНІ НЕВІДОМИЙ ІНТЕРВАЛ ПОЧАТОК КІНЕЦЬ НАСТУПНІ 24 ГОДИНИ ЗМІШАНИЙ НЕВІДОМО ПРОГНОЗ НЕ ВИМІРЮВАННЯ ДАНИХ +-.:0123456789"))
        if(c!=U' ') assert(report_glyph(c)!=report_glyph(U'?'));
    const Interval cells[]{{t,t+1800,Slot::scheduled_on},{t+1800,t+2700,Slot::scheduled_off},
        {t+2700,t+3600,Slot::possible_off},{t+3600,t+5400,Slot::scheduled_off},
        {t+5400,t+7200,Slot::possible_off}};
    Feed f{scope,Mode::scheduled,t-1,t,t+86400,cells,5};
    ScheduleCache cache(scope);
    assert(cache.replace(f,{t,1000,true},true)==Update::accepted);
    assert(!schedule_report_png(cache,{t,1000,true},nullptr,nullptr));
    assert(!schedule_report_png(cache,{t,1000,true},deny,nullptr));
    emit(cache,{t,1000,true},argv[1]);
    emit(cache,{t+901,902000,true},argv[2]);
    f.mode=Mode::emergency; f.published=t; f.count=0; f.intervals=nullptr;
    assert(cache.replace(f,{t+902,903000,true},true)==Update::accepted);
    emit(cache,{t+902,903000,true},argv[3]);
    std::puts("Schedule PNG: PASS (qualified snapshot, expiry, emergency, sink failure)");
}
