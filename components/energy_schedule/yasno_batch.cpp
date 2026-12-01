#include "yasno_batch.hpp"

namespace powerwatch::schedule {
namespace {
bool collect(const YasnoDay* days,std::size_t count,Scope expected,
             Clock received,Schedule& out) {
    if(!days || !count || count>yasno_max_days) return false;
    for(std::size_t i=0;i<count;++i) {
        Schedule day{};
        if(!normalize_yasno_day(days[i],expected,received,day)) return false;
        if(!i) {
            if(received.epoch<day.valid_from) return false;
            if(day.mode==Mode::emergency && count!=1) return false;
            out=day;
            continue;
        }
        if(day.mode!=Mode::scheduled || out.mode!=Mode::scheduled ||
           day.published!=out.published || day.valid_from!=out.valid_until ||
           day.valid_until-out.valid_from>max_horizon_s ||
           day.count>max_intervals-out.count) return false;
        for(std::size_t j=0;j<day.count;++j)
            out.intervals[out.count+j]=day.intervals[j];
        out.count+=day.count;
        out.valid_until=day.valid_until;
    }
    return true;
}
}
bool normalize_yasno_batch(const YasnoDay* days,std::size_t count,
                           Scope expected,Clock received,Schedule& out) {
    out={};
    if(collect(days,count,expected,received,out)) return true;
    out={};
    return false;
}
Update replace_yasno_batch(ScheduleCache& cache,const YasnoDay* days,
                           std::size_t count,Clock received,bool qualified) {
    Schedule model{};
    if(!qualified || !normalize_yasno_batch(days,count,cache.scope(),received,model))
        return cache.replace({},received,false);
    return cache.replace({model.scope,model.mode,model.published,model.valid_from,
        model.valid_until,model.intervals.data(),model.count},received,true);
}
}
