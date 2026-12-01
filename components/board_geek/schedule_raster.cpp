#include "schedule_raster.hpp"
#include "monitor_band.hpp"

namespace powerwatch::geek {
using namespace schedule;
namespace {
using namespace detail;
constexpr std::uint16_t mixed=0x9b3f;
std::uint16_t bucket_color(Bucket b) {
    switch(b) {
    case Bucket::planned_on:return green;
    case Bucket::planned_off:return red;
    case Bucket::possible_off:return amber;
    case Bucket::mixed:return mixed;
    default:return muted;
    }
}
bool known(DisplayStatus status) {
    return status==DisplayStatus::planned_on || status==DisplayStatus::planned_off ||
        status==DisplayStatus::possible_off;
}
bool scheduled(DisplayStatus status) {
    return known(status) || status==DisplayStatus::gap;
}
void status_panel(Band& b,DisplayStatus status) {
    b.rect(5,42,125,39,panel);
    b.text(10,46,std::u32string_view(U"ЗА ГРАФІКОМ"),1,muted);
    switch(status) {
    case DisplayStatus::planned_on:
        b.text(10,60,std::u32string_view(U"Є СВІТЛО"),2,green); break;
    case DisplayStatus::planned_off:
        b.text(10,60,std::u32string_view(U"НЕМАЄ"),2,red); break;
    case DisplayStatus::possible_off:
        b.text(10,56,std::u32string_view(U"МОЖЛИВЕ"),1,amber);
        b.text(10,67,std::u32string_view(U"ВІДКЛЮЧЕННЯ"),1,amber); break;
    case DisplayStatus::emergency:
        b.rect(5,42,125,39,panel);
        b.text(10,48,std::u32string_view(U"ЕКСТРЕНІ"),2,amber);
        b.text(10,66,std::u32string_view(U"ВІДКЛЮЧЕННЯ"),1,amber); break;
    default:
        b.text(10,60,std::u32string_view(
            status==DisplayStatus::gap?U"НЕВІДОМО":U"НЕМАЄ ДАНИХ"),1,muted);
        break;
    }
}
void interval_panel(Band& b,const ScheduleScreen& m) {
    b.text(8,89,std::u32string_view(U"КІНЕЦЬ ІНТЕРВАЛУ"),1,muted);
    if(!known(m.status) || !m.interval_end[0]) {
        b.text(8,103,std::string_view("--"),1,muted); return;
    }
    b.text(8,101,std::string_view(m.interval_end.data(),10),1,white);
    b.text(8,112,std::string_view(m.interval_end.data()+11,15),1,white);
}
void timeline(Band& b,const ScheduleScreen& m) {
    b.text(8,128,std::u32string_view(U"НАСТУПНІ 24 ГОД"),1,muted);
    constexpr std::string_view labels[]{"+00","+06","+12","+18"};
    for(unsigned r=0;r<4;++r) {
        const int y=140+static_cast<int>(r)*16;
        b.text(5,y+2,labels[r],1,muted);
        for(unsigned c=0;c<12;++c) {
            const auto v=scheduled(m.status)?m.slots[r*12+c]:Bucket::unknown;
            b.rect(27+static_cast<int>(c)*8,y,7,11,bucket_color(v));
        }
    }
}
void legend(Band& b) {
    b.rect(8,209,7,7,green); b.text(18,209,std::u32string_view(U"Є"),1,muted);
    b.rect(33,209,7,7,red); b.text(43,209,std::u32string_view(U"НІ"),1,muted);
    b.rect(67,209,7,7,amber); b.text(77,209,std::u32string_view(U"МОЖЛ."),1,muted);
    b.rect(8,223,7,7,mixed); b.text(18,223,std::u32string_view(U"ЗМІШ."),1,muted);
    b.rect(67,223,7,7,muted); b.text(77,223,std::u32string_view(U"НЕВІД."),1,muted);
}
}
ScheduleScreen schedule_screen(ScheduleCache& cache,Clock now) {
    ScheduleScreen out{};
    const auto display=schedule_display(cache,now);
    const auto view=cache.timeline(now);
    out.provider=valid_scope(cache.scope())?cache.scope().provider:Provider::none;
    out.status=display.status;
    if(scheduled(out.status) && view.mode==Mode::scheduled) {
        out.interval_end=display.interval_end;
        out.slots=view.slots;
    } else if(out.status!=DisplayStatus::emergency || view.mode!=Mode::emergency) {
        out.status=DisplayStatus::unavailable;
    }
    return out;
}
bool render_schedule_band(const ScheduleScreen& m,int y,int rows,
                          std::uint16_t* pixels,std::size_t capacity) {
    using namespace detail;
    if(!valid_band(y,rows,pixels,capacity)) return false;
    Band b{y,rows,pixels};
    b.rect(0,0,monitor_width,monitor_height,bg);
    b.text(8,8,std::u32string_view(U"ГРАФІК"),2,white);
    b.text(8,27,std::u32string_view(m.provider==Provider::yasno?U"YASNO":
        m.provider==Provider::dtek?U"ДТЕК":U"--"),1,muted);
    status_panel(b,m.status);
    interval_panel(b,m);
    timeline(b,m);
    legend(b);
    return true;
}
}
