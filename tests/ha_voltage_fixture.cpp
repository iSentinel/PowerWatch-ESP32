#include "ha_voltage.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::ha;
using namespace powerwatch::management;
namespace {
constexpr std::string_view id="1234567890abcdef";
void emit(const Message& m) {
    std::printf("%s\t%s\t%u\n",m.topic.data(),m.payload.data(),m.retain?1U:0U);
}
}
int main() {
    Message m{};
    DeviceStatus s{};
    s.uptime_ms=1000; s.network=true; s.voltage={2302,0,no_voltage};
    for(unsigned p=0;p<3;++p) {
        assert(voltage_discovery(id,p,m)); emit(m);
        assert(voltage_state(id,p,s,1000,m)); emit(m);
    }
    assert(voltage_state(id,0,s,2000,m)); emit(m);
    assert(voltage_state(id,0,s,2001,m)); emit(m);
    assert(voltage_state(id,0,s,999,m)); emit(m);
    s.network=false;
    assert(voltage_state(id,0,s,1000,m)); emit(m);
    for(auto bad:{"","0000000000000000","1234567890ABCDEf","1234567890abcde/","1234567890abcde+"}) {
        assert(!voltage_discovery(bad,0,m) && !m.topic[0] && !m.payload[0] && !m.retain);
        assert(!voltage_state(bad,0,s,1000,m) && !m.topic[0]);
    }
    assert(!voltage_discovery(id,3,m) && !m.topic[0]);
    assert(!voltage_state(id,3,s,1000,m) && !m.topic[0]);
    s.network=true;
    for(unsigned i=0;i<startup_items;++i) {
        assert(startup_message(id,static_cast<StartupItem>(i),s,1000,m));
        emit(m);
    }
    assert(!startup_message(id,StartupItem::online,s,2001,m) && !m.topic[0]);
    assert(!startup_message(id,StartupItem::online,s,999,m) && !m.topic[0]);
    s.network=false;
    assert(!startup_message(id,StartupItem::online,s,1000,m) && !m.topic[0]);
    assert(!startup_message(id,static_cast<StartupItem>(255),s,1000,m) && !m.topic[0]);
    assert(!availability("bad",true,m) && !m.topic[0]);
    assert(availability(id,false,m) && m.retain);
}
