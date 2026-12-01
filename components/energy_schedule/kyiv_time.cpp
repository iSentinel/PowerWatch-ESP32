#include "kyiv_time.hpp"
#include <array>

namespace powerwatch::schedule {
namespace {
constexpr std::array<unsigned,12> month_days{31,28,31,30,31,30,31,31,30,31,30,31};
bool valid(KyivLocal d) {
    return (d.year==2026 || d.year==2027) && d.month>=1 && d.month<=12 &&
        d.day>=1 && d.day<=month_days[d.month-1] && d.hour<24 &&
        d.minute<60 && d.second<60 &&
        (!d.offset_minutes || d.offset_minutes==120 || d.offset_minutes==180);
}
std::int64_t naive(KyivLocal d) {
    // Both supported years are common years. Origin 2026-01-01 UTC.
    unsigned days=(d.year-2026)*365+d.day-1;
    for(unsigned m=1;m<d.month;++m) days+=month_days[m-1];
    return 1767225600LL+86400LL*days+3600LL*d.hour+60LL*d.minute+d.second;
}
unsigned offset_at(std::int64_t utc,unsigned year) {
    // Current Europe/Kyiv rule snapshot, transitions at 01:00 UTC.
    const auto start=naive({year,3,year==2026?29U:28U,1,0,0,0});
    const auto end=naive({year,10,year==2026?25U:31U,1,0,0,0});
    return utc>=start && utc<end?180:120;
}
}
bool kyiv_to_utc(KyivLocal local,std::int64_t& epoch) {
    epoch=0;
    if(!valid(local)) return false;
    unsigned matches=0;
    std::int64_t chosen=0;
    for(unsigned offset:{120U,180U}) {
        if(local.offset_minutes && local.offset_minutes!=offset) continue;
        const auto candidate=naive(local)-60LL*offset;
        if(offset_at(candidate,local.year)==offset) {
            ++matches; chosen=candidate;
        }
    }
    if(matches!=1) return false;
    epoch=chosen;
    return true;
}
bool utc_to_kyiv(std::int64_t epoch,KyivLocal& local) {
    local={};
    for(unsigned year:{2026U,2027U}) {
        const auto offset=offset_at(epoch,year);
        const auto start=naive({year,1,1});
        const auto end=start+365*86400LL;
        if(epoch<start-60LL*offset || epoch>=end-60LL*offset) continue;
        const auto seconds=epoch+60LL*offset-start;
        auto days=static_cast<unsigned>(seconds/86400);
        unsigned month=1;
        while(days>=month_days[month-1]) {
            days-=month_days[month-1]; ++month;
        }
        local={year,month,days+1,static_cast<unsigned>((seconds/3600)%24),
            static_cast<unsigned>((seconds/60)%60),static_cast<unsigned>(seconds%60),offset};
        return true;
    }
    return false;
}

}
