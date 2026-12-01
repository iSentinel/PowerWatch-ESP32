#include "status_json.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
using namespace powerwatch::management;
using namespace powerwatch::schedule;
void emit(const DeviceStatus& s) {
    char data[status_json_capacity]{};
    const auto n=status_json(s,data,sizeof(data));
    assert(n && n==std::strlen(data));
    std::puts(data);
    char small[8]{};
    assert(!status_json(s,small,sizeof(small)) && !small[0]);
    assert(!status_json(s,nullptr,0));
    assert(!status_json(s,data,n) && !data[0]);
    assert(status_json(s,data,n+1)==n);
}
int main() {
    DeviceStatus s{};
    emit(s);
    s.uptime_ms=123456; s.network=true; s.supply=Supply::partial;
    s.voltage={2302,0,no_voltage};
    s.telegram=Service::running; s.healthchecks=Service::waiting;
    s.resources={10000,8000,9000,123456,s.uptime_ms,true};
    s.forecast_mode=Mode::scheduled; s.forecast_slot=Slot::scheduled_off;
    s.forecast_interval_end=1796085000;
    emit(s);
    s.uptime_ms=std::numeric_limits<std::uint64_t>::max();
    s.resources={0xffffffffU,0xffffffffU,0xffffffffU,0xffffffffU,s.uptime_ms,true};
    s.voltage={4000,4001,1}; s.supply=Supply::unknown;
    emit(s);
    s.network=false; s.supply=Supply::present;
    s.forecast_mode=Mode::emergency;
    s.resources.internal_free=1;
    s.telegram=static_cast<Service>(255);
    emit(s);
}
