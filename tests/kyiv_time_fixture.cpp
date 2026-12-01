#include "kyiv_time.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
int main() {
    // Machine-readable output for an independent Python zoneinfo oracle.
    unsigned y,m,d,h,min,sec,off;
    while(std::scanf("%u %u %u %u %u %u %u",&y,&m,&d,&h,&min,&sec,&off)==7) {
        std::int64_t epoch=-1;
        if(kyiv_to_utc({y,m,d,h,min,sec,off},epoch))
        {
            KyivLocal back{};
            assert(utc_to_kyiv(epoch,back));
            assert(back.year==y && back.month==m && back.day==d &&
                   back.hour==h && back.minute==min && back.second==sec);
            assert(!off || back.offset_minutes==off);
            std::int64_t roundtrip=0;
            assert(kyiv_to_utc(back,roundtrip) && roundtrip==epoch);
            std::printf("%lld\n",static_cast<long long>(epoch));
        }
        else { assert(epoch==0); std::puts("invalid"); }
    }
}
