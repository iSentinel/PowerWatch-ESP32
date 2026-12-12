#include "periodic_measurement.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;

int main() {
    constexpr IPv4 meter{192,168,1,10};
    constexpr CadenceThresholds limits{1800,2070,2530,2600};
    using Q=PeriodicQuality;
    assert(valid_cadence_thresholds(limits));
    assert(cadence_quality(1800,limits)==Q::critical_low);
    assert(cadence_quality(2070,limits)==Q::warning_low);
    assert(cadence_quality(2071,limits)==Q::normal);
    assert(cadence_quality(2530,limits)==Q::warning_high);
    assert(cadence_quality(2600,limits)==Q::critical_high);
    BoundMeasurement m{meter,{}};
    m.snapshot.observation={{{{230.0F,true},{230.0F,true},{230.0F,true}}},
                            100,true};
    m.snapshot.published_ms=100;
    m.snapshot.state=MainsState::present;
    m.snapshot.last_event={{SupplyChange::baseline,MainsState::unknown,
                           MainsState::present,100,false},1};
    const auto old=cadence_measurement(meter,m,100,true,limits);
    assert(old.valid && old.observed_ms==100 && old.event_sequence==1);
    m.snapshot.observation.phases[1].volts=235.0F;
    const auto current=cadence_measurement(meter,m,100,true,limits);
    assert(current.valid && current.phases[1].decivolts==2350);
    assert(old.phases[1].decivolts==2300);
    assert(comparable_cadence_measurements(old,current));
    auto different=current;
    different.meter={192,168,1,11};
    assert(!comparable_cadence_measurements(old,different));
    different=current;
    different.limits.warning_low=2080;
    assert(!comparable_cadence_measurements(old,different));
    different=current;
    different.event_sequence=2;
    assert(!comparable_cadence_measurements(old,different));
    different=current;
    different.observed_ms=99;
    assert(!comparable_cadence_measurements(old,different));
    different=current;
    different.valid=false;
    assert(!comparable_cadence_measurements(old,different));
    m.snapshot.published_ms=99;
    assert(!cadence_measurement(meter,m,100,true,limits).valid);
    m.snapshot.published_ms=100;
    assert(desired_periodic_ms(old.phases,current.phases,true,60000)==10000);
    assert(!periodic_due(100,10100,10000,10000,0,true,false));
    assert(!cadence_measurement(meter,m,4101,true,limits).valid);
    assert(!cadence_measurement(meter,m,99,true,limits).valid);
    assert(!cadence_measurement(meter,m,100,false,limits).valid);
    assert(!cadence_measurement({192,168,1,11},m,100,true,limits).valid);
    assert(!cadence_measurement(meter,m,100,true,{1800,1800,2530,2600}).valid);
    m.snapshot.observation.phases[0].volts=0;
    assert(!cadence_measurement(meter,m,100,true,limits).valid);
    m.snapshot.observation.phases[0].volts=401;
    assert(!cadence_measurement(meter,m,100,true,limits).valid);
    m.snapshot.observation.phases[0].volts=std::numeric_limits<float>::quiet_NaN();
    assert(!cadence_measurement(meter,m,100,true,limits).valid);
    m.snapshot.observation.phases[0].volts=230;
    m.snapshot.locked=true;
    assert(!cadence_measurement(meter,m,100,true,limits).valid);
    std::puts("Periodic measurement projection: PASS (advisory only)");
}
