#include "schedule_profile.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::schedule;
int main() {
    ScheduleRecord bytes{};
    ScheduleProfile out{};
    const ScheduleAdmission all{true,true,true,true,true};
    assert(encode_schedule_profile({},bytes) && decode_schedule_profile(bytes,out));
    assert(!out.enabled && !schedule_admitted(out,all));
    for(auto provider:{Provider::yasno,Provider::dtek}) {
        const ScheduleProfile p{true,{provider,0x123456789abcdef0ULL},300};
        assert(encode_schedule_profile(p,bytes) && decode_schedule_profile(bytes,out));
        assert(out.enabled && out.scope==p.scope && out.refresh_seconds==300);
        assert(bytes[8]==0xf0 && bytes[15]==0x12 && bytes[16]==0x2c && bytes[17]==1);
        assert(schedule_admitted(out,all));
        for(unsigned gate=0;gate<5;++gate) {
            auto g=all;
            if(gate==0) g.opt_in=false;
            if(gate==1) g.contract_qualified=false;
            if(gate==2) g.scope_resolved=false;
            if(gate==3) g.trusted_time=false;
            if(gate==4) g.transport_qualified=false;
            assert(!schedule_admitted(out,g));
        }
        for(unsigned i=0;i<bytes.size();++i) {
            auto bad=bytes; bad[i]^=1;
            assert(!decode_schedule_profile(bad,out) && !out.enabled);
        }
    }
    assert(!encode_schedule_profile({false,{Provider::yasno,1},0},bytes));
    assert(!encode_schedule_profile({false,{},300},bytes));
    assert(!encode_schedule_profile({true,{Provider::none,1},300},bytes));
    assert(!encode_schedule_profile({true,{Provider::yasno,0},300},bytes));
    assert(!encode_schedule_profile({true,{Provider::dtek,1},59},bytes));
    assert(!encode_schedule_profile({true,{Provider::dtek,1},601},bytes));
    assert(encode_schedule_profile({true,{Provider::dtek,1},60},bytes));
    assert(encode_schedule_profile({true,{Provider::dtek,1},600},bytes));
    std::puts("Schedule profile: PASS (48 corruptions, disabled, bounds, five admission gates)");
}
