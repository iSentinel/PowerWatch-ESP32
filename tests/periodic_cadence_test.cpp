#include "periodic_cadence.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;

int main() {
    using Q=PeriodicQuality;
    CadenceSnapshot old{{{2300,Q::normal,true},{2300,Q::normal,true},
                         {2300,Q::normal,true}}};
    auto current=old;
    assert(desired_periodic_ms(old,current,true,5000)==60000);
    assert(desired_periodic_ms(old,current,true,90000)==90000);
    for (std::size_t i=0;i<3;++i) {
        current=old;
        current[i].decivolts=2319;
        assert(desired_periodic_ms(old,current,true,60000)==60000);
        current[i].decivolts=2320;
        assert(desired_periodic_ms(old,current,true,60000)==15000);
        current[i].decivolts=2350;
        assert(desired_periodic_ms(old,current,true,60000)==10000);
        current[i].decivolts=2250;
        assert(desired_periodic_ms(old,current,true,60000)==10000);
        current=old;
        current[i].quality=Q::warning_low;
        assert(desired_periodic_ms(old,current,true,60000)==10000);
        current[i].fresh=false;
        assert(desired_periodic_ms(old,current,true,60000)==10000);
        assert(desired_periodic_ms(current,current,true,60000)==60000);
        assert(desired_periodic_ms(current,old,true,60000)==10000);
    }
    current=old;
    current[1].decivolts=2320;
    current[2].decivolts=2350;
    assert(desired_periodic_ms(old,current,true,60000)==10000);
    assert(desired_periodic_ms(old,current,false,45000)==45000);
    current[0].decivolts=4001;
    assert(!valid_cadence_phase(current[0]));
    current[0]={2300,static_cast<Q>(255),true};
    assert(!valid_cadence_phase(current[0]));
    assert(!periodic_due(1000,60999,10000,10000,0,true,false));
    assert(periodic_due(1000,61000,10000,10000,0,true,false));
    assert(!periodic_due(1000,61000,10000,70000,0,true,false));
    assert(!periodic_due(1000,71000,10000,70000,71001,true,false));
    assert(periodic_due(1000,71001,10000,70000,71001,true,false));
    assert(!periodic_due(1000,100000,10000,0,0,false,false));
    assert(!periodic_due(1000,100000,10000,0,0,true,true));
    assert(!periodic_due(1000,999,10000,0,0,true,false));
    const auto max=std::numeric_limits<std::uint64_t>::max();
    assert(!periodic_due(max-1,max,10000,0,0,true,false));
    std::puts("Periodic cadence advisory: PASS (no delivery authorization)");
}
