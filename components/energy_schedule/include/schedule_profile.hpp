#pragma once
#include "energy_schedule.hpp"

namespace powerwatch::schedule {
constexpr std::uint32_t min_refresh_seconds=60,max_refresh_seconds=600;
using ScheduleRecord=std::array<std::uint8_t,24>;
struct ScheduleProfile {
    bool enabled=false;
    Scope scope{};
    std::uint32_t refresh_seconds=0;
};
bool valid_schedule_profile(const ScheduleProfile& profile);
bool encode_schedule_profile(const ScheduleProfile& profile,ScheduleRecord& record);
bool decode_schedule_profile(const ScheduleRecord& record,ScheduleProfile& out);
// These are admission prerequisites, not evidence of a qualified API.
struct ScheduleAdmission {
    bool opt_in=false,contract_qualified=false,scope_resolved=false;
    bool trusted_time=false,transport_qualified=false;
};
bool schedule_admitted(const ScheduleProfile& profile,ScheduleAdmission gate);
}
