#include "yasno_day.hpp"

namespace powerwatch::schedule {
namespace {
bool midnight(KyivLocal d) { return !d.hour && !d.minute && !d.second; }
Slot kind(YasnoSlot slot) {
    switch(slot) {
    case YasnoSlot::not_planned:return Slot::scheduled_on;
    case YasnoSlot::definite:return Slot::scheduled_off;
    default:return Slot::unknown;
    }
}
}
bool normalize_yasno_day(const YasnoDay& d,Scope expected,Clock received,Schedule& out) {
    out={};
    std::int64_t begin=0,end=0;
    if(expected.provider!=Provider::yasno || !(expected==d.scope) ||
        !midnight(d.midnight) || !midnight(d.next_midnight) ||
        !kyiv_to_utc(d.midnight,begin) || !kyiv_to_utc(d.next_midnight,end) ||
        end-begin<23*3600 || end-begin>25*3600 || d.count>max_intervals ||
        (d.count && !d.slots)) return false;
    if(d.status==YasnoStatus::emergency)
        return normalize({d.scope,Mode::emergency,d.published,begin,end,nullptr,0},
                         expected,received,out);
    if(d.status!=YasnoStatus::applies || end-begin!=86400) return false;
    std::array<Interval,max_intervals> slots{};
    for(std::size_t i=0;i<d.count;++i) {
        const auto& m=d.slots[i];
        if(m.begin>=m.end || m.end>1440 ||
           (m.kind!=YasnoSlot::not_planned && m.kind!=YasnoSlot::definite &&
            m.kind!=YasnoSlot::unknown)) return false;
        slots[i]={begin+60LL*m.begin,begin+60LL*m.end,kind(m.kind)};
    }
    return normalize({d.scope,Mode::scheduled,d.published,begin,end,slots.data(),d.count},
                     expected,received,out);
}
}
