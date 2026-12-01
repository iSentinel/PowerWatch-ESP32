#include "status_csv.hpp"
#include "status_json.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

using namespace powerwatch::management;
using namespace powerwatch::schedule;
namespace {
void emit(const DeviceStatus& s,const std::string& prefix) {
    char csv[status_csv_capacity]{},json[status_json_capacity]{};
    const auto n=status_csv(s,csv,sizeof(csv));
    assert(n && n==std::strlen(csv));
    assert(status_json(s,json,sizeof(json)));
    for(auto entry:{std::pair<const char*,const char*>{".csv",csv},{".json",json}}) {
        auto* f=std::fopen((prefix+entry.first).c_str(),"wb");
        assert(f);
        const auto size=std::strlen(entry.second);
        assert(std::fwrite(entry.second,1,size,f)==size);
        assert(std::fclose(f)==0);
    }
    assert(!status_csv(s,nullptr,sizeof(csv)));
    assert(!status_csv(s,csv,0));
    for(std::size_t cap=1;cap<=n;++cap) {
        csv[0]='x';
        assert(!status_csv(s,csv,cap) && !csv[0]);
    }
    assert(status_csv(s,csv,n+1)==n);
}
}
int main(int argc,char** argv) {
    assert(argc==2);
    const std::string base=std::string(argv[1])+"/";
    DeviceStatus s{};
    emit(s,base+"blank");
    s.network=true; s.uptime_ms=1234; s.supply=Supply::partial;
    s.voltage={2302,0,no_voltage}; s.telegram=Service::running;
    s.healthchecks=Service::waiting;
    s.resources={10000,8000,9000,123456,s.uptime_ms,true};
    s.forecast_mode=Mode::scheduled; s.forecast_slot=Slot::scheduled_off;
    s.forecast_interval_end=1796085000;
    emit(s,base+"partial");
    s.uptime_ms=std::numeric_limits<std::uint64_t>::max();
    s.resources={0xffffffffU,0xffffffffU,0xffffffffU,0xffffffffU,s.uptime_ms,true};
    s.voltage={4000,4001,1};
    emit(s,base+"maximum");
    s.network=false; s.resources.internal_free=1;
    s.forecast_mode=Mode::emergency; s.telegram=static_cast<Service>(255);
    emit(s,base+"denied");
    s.forecast_mode=Mode::scheduled; s.forecast_slot=static_cast<Slot>(255);
    emit(s,base+"invalid_slot");
    s.forecast_slot=Slot::scheduled_on; s.forecast_interval_end=1;
    emit(s,base+"invalid_time");
    s.uptime_ms=100000;
    s.resources={10000,8000,9000,123456,39999,true};
    emit(s,base+"stale_resources");
    s.resources.published_ms=100001;
    emit(s,base+"future_resources");
    std::puts("Status CSV fixture: PASS (bounded output and capacity sweep)");
}
