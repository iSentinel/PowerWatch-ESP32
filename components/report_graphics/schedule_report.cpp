#include "schedule_report.hpp"
#include "report_font.hpp"
#include "schedule_display.hpp"
#include "kyiv_time.hpp"
#include <algorithm>
#include <cstdio>
#include <string_view>

namespace powerwatch::graphics {
namespace {
using namespace schedule;
enum Color : std::uint8_t { bg,panel,white,muted,green,red,amber,purple };
constexpr Rgb palette[]={{12,19,31},{23,34,50},{241,245,249},{148,163,184},
                         {52,211,153},{248,113,113},{251,191,36},{167,139,250}};
static_assert(sizeof(palette)/sizeof(palette[0])==schedule_colors);
struct Row {
    int y;
    std::uint8_t* pixels;
    void rect(int x,int top,int w,int h,Color c) {
        if(y<top || y>=top+h) return;
        const int a=std::max(0,x),b=std::min(static_cast<int>(schedule_width),x+w);
        if(a<b) std::fill(pixels+a,pixels+b,c);
    }
    void text(int x,int top,std::u32string_view value,int scale,Color c) {
        if(y<top || y>=top+7*scale) return;
        for(auto ch:value) {
            const auto bits=report_glyph(ch)[(y-top)/scale];
            for(int k=0;k<5;++k)
                if(bits&(1U<<(4-k))) rect(x+k*scale,y,scale,1,c);
            x+=6*scale;
        }
    }
    void stamp(int x,int top,const std::array<char,27>& value) {
        if(!value[0]) { text(x,top,U"--",2,muted); return; }
        std::array<char32_t,26> chars{};
        for(std::size_t i=0;i<chars.size();++i)
            chars[i]=static_cast<unsigned char>(value[i]);
        text(x,top,{chars.data(),chars.size()},2,white);
    }
};
struct Snapshot {
    Provider provider=Provider::none;
    DisplayStatus status=DisplayStatus::unavailable;
    std::array<char,27> start{},end{};
    std::array<Bucket,timeline_buckets> cells{};
};
void format_start(std::int64_t epoch,std::array<char,27>& value) {
    KyivLocal d{};
    if(!utc_to_kyiv(epoch,d)) return;
    const auto n=std::snprintf(value.data(),value.size(),
        "%02u.%02u.%04u %02u:%02u:%02u +%02u:%02u",
        d.day,d.month,d.year,d.hour,d.minute,d.second,
        d.offset_minutes/60,d.offset_minutes%60);
    if(n!=26) value={};
}
Snapshot capture(ScheduleCache& cache,Clock now) {
    Snapshot out{};
    const auto display=schedule_display(cache,now);
    const auto timeline=cache.timeline(now);
    if(valid_scope(cache.scope())) out.provider=cache.scope().provider;
    if(timeline.mode==Mode::emergency && display.status==DisplayStatus::emergency) {
        out.status=DisplayStatus::emergency; return out;
    }
    if(timeline.mode!=Mode::scheduled || display.status==DisplayStatus::unavailable ||
       display.status==DisplayStatus::emergency) return out;
    format_start(timeline.start,out.start);
    if(!out.start[0]) return out;
    out.status=display.status; out.end=display.interval_end; out.cells=timeline.slots;
    return out;
}
Color color(Bucket b) {
    switch(b) {
    case Bucket::planned_on:return green;
    case Bucket::planned_off:return red;
    case Bucket::possible_off:return amber;
    case Bucket::mixed:return purple;
    default:return muted;
    }
}
void status(Row& row,DisplayStatus s) {
    switch(s) {
    case DisplayStatus::planned_on:row.text(36,78,U"ЗА ГРАФІКОМ Є СВІТЛО",3,green);break;
    case DisplayStatus::planned_off:row.text(36,78,U"ЗА ГРАФІКОМ НЕМАЄ СВІТЛА",3,red);break;
    case DisplayStatus::possible_off:row.text(36,78,U"МОЖЛИВЕ ВІДКЛЮЧЕННЯ",3,amber);break;
    case DisplayStatus::emergency:row.text(36,78,U"ЕКСТРЕНІ ВІДКЛЮЧЕННЯ",3,amber);break;
    case DisplayStatus::gap:row.text(36,78,U"НЕВІДОМИЙ ІНТЕРВАЛ",3,muted);break;
    default:row.text(36,78,U"НЕМАЄ ДАНИХ",3,muted);break;
    }
}
void timeline(Row& row,const Snapshot& m) {
    row.text(24,166,U"НАСТУПНІ 24 ГОДИНИ",2,white);
    for(unsigned i=0;i<m.cells.size();++i)
        row.rect(24+static_cast<int>(i)*14,188,12,28,color(m.cells[i]));
    row.text(24,223,U"+00",2,muted);
    row.text(192,223,U"+06",2,muted);
    row.text(360,223,U"+12",2,muted);
    row.text(528,223,U"+18",2,muted);
    row.text(660,223,U"+24",2,muted);
}
void legend(Row& row) {
    row.rect(24,251,12,12,green); row.text(42,250,U"Є СВІТЛО",2,muted);
    row.rect(220,251,12,12,red); row.text(238,250,U"НЕМАЄ",2,muted);
    row.rect(382,251,12,12,amber); row.text(400,250,U"МОЖЛИВЕ",2,muted);
    row.rect(24,275,12,12,purple); row.text(42,274,U"ЗМІШАНИЙ",2,muted);
    row.rect(220,275,12,12,muted); row.text(238,274,U"НЕВІДОМО",2,muted);
    row.text(24,302,U"ПРОГНОЗ - НЕ ВИМІРЮВАННЯ",2,muted);
}
bool render(void* ctx,unsigned y,std::uint8_t* pixels,std::size_t width) {
    if(!ctx || !pixels || width!=schedule_width || y>=schedule_height) return false;
    const auto& m=*static_cast<const Snapshot*>(ctx);
    Row row{static_cast<int>(y),pixels};
    row.rect(0,0,schedule_width,schedule_height,bg);
    row.text(24,12,U"ГРАФІК ВІДКЛЮЧЕНЬ",3,white);
    row.text(24,44,m.provider==Provider::yasno?U"YASNO":
        m.provider==Provider::dtek?U"ДТЕК":U"--",2,muted);
    row.rect(24,66,672,90,panel);
    status(row,m.status);
    row.text(36,111,U"ПОЧАТОК ПРОГНОЗУ",2,muted);
    row.stamp(36,133,m.start);
    row.text(372,111,U"КІНЕЦЬ ІНТЕРВАЛУ",2,muted);
    row.stamp(372,133,m.end);
    timeline(row,m);
    legend(row);
    return true;
}
}
bool schedule_report_png(schedule::ScheduleCache& cache,schedule::Clock now,
                         ByteSink sink,void* context) {
    if(!sink) return false;
    auto snapshot=capture(cache,now);
    return indexed_png(schedule_width,schedule_height,palette,schedule_colors,
                       render,&snapshot,sink,context);
}
}
