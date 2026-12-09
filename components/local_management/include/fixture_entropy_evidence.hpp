#pragma once
#include "fixture_boot_entropy.hpp"

namespace powerwatch::management {
enum class FixtureSourceState { unknown,inactive,active };
// Only SAR ADC source state. Not RF state, entropy quality or ownership.
struct FixtureSourceSnapshot {
    bool clock=false,reset=false,digital=false,clock8m=false;
    unsigned power=0;
    bool adc_read=false,timer=false,gated=false;
    bool operator==(const FixtureSourceSnapshot& b) const {
        return clock==b.clock && reset==b.reset && digital==b.digital &&
            clock8m==b.clock8m && power==b.power && adc_read==b.adc_read &&
            timer==b.timer && gated==b.gated;
    }
};
FixtureSourceState classify_fixture_source(const FixtureSourceSnapshot& a,
    const FixtureSourceSnapshot& b);
// Read-only SDK register evidence, requiring external whole-boot isolation.
// Never access ADC registers while its clock is off or reset asserted.
FixtureSourceState read_fixture_source_state();
// No ADC peripheral reads, even if clock/reset indicate active hardware.
// Without independently verified isolation, never classify active.
FixtureSourceState read_fixture_source_passive();
// External evidence is independently established; source flags from the
// external callback are ignored and replaced by register observations.
class FixtureEntropyObserver {
public:
    using Check=FixtureBootEntropy::Check;
    FixtureEntropyObserver(Check external,void* context):external_(external),context_(context) {}
    static FixtureEntropyEvidence check(void* context);
private:
    Check external_;
    void* context_;
};
}
