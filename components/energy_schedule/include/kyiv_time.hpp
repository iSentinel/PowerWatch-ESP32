#pragma once
#include <cstdint>

namespace powerwatch::schedule {
// Explicitly versioned rule profile, not a general timezone database.
// 2026-2027 only, pending review of future legislation/tzdata.
struct KyivLocal {
    unsigned year=0,month=0,day=0,hour=0,minute=0,second=0;
    // 0 requests unique inference; 120/180 disambiguates the fall fold.
    unsigned offset_minutes=0;
};
bool kyiv_to_utc(KyivLocal local,std::int64_t& epoch);
// Returns the explicit UTC offset, including both sides of the fall fold.
bool utc_to_kyiv(std::int64_t epoch,KyivLocal& local);
}
