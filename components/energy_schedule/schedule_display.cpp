#include "schedule_display.hpp"
#include "kyiv_time.hpp"
#include <cstdio>

namespace powerwatch::schedule {
namespace {
void format_end(std::int64_t epoch,std::array<char,27>& text) {
    KyivLocal d{};
    if(!epoch || !utc_to_kyiv(epoch,d)) return;
    const auto n=std::snprintf(text.data(),text.size(),
        "%02u.%02u.%04u %02u:%02u:%02u +%02u:%02u",
        d.day,d.month,d.year,d.hour,d.minute,d.second,
        d.offset_minutes/60,d.offset_minutes%60);
    if(n!=26) text={};
}
}
ScheduleDisplay schedule_display(ScheduleCache& cache,Clock now) {
    ScheduleDisplay out{};
    const auto scope=cache.scope();
    out.source=scope.provider==Provider::yasno?"YASNO":
        scope.provider==Provider::dtek?"ДТЕК":"";
    const auto view=cache.view(now);
    if(view.mode==Mode::emergency) {
        out.status=DisplayStatus::emergency;
        out.label="ЕКСТРЕНІ ВІДКЛЮЧЕННЯ";
        return out;
    }
    if(view.mode!=Mode::scheduled) return out;
    switch(view.slot) {
    case Slot::scheduled_on:
        out.status=DisplayStatus::planned_on; out.label="ЗА ГРАФІКОМ Є СВІТЛО"; break;
    case Slot::scheduled_off:
        out.status=DisplayStatus::planned_off; out.label="ЗА ГРАФІКОМ НЕМАЄ СВІТЛА"; break;
    case Slot::possible_off:
        out.status=DisplayStatus::possible_off; out.label="МОЖЛИВЕ ВІДКЛЮЧЕННЯ"; break;
    default:
        out.status=DisplayStatus::gap; out.label="НЕВІДОМИЙ ІНТЕРВАЛ"; return out;
    }
    format_end(view.interval_end,out.interval_end);
    return out;
}
}
