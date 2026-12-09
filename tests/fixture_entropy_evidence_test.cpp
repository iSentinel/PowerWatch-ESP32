#include "fixture_entropy_evidence.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::management;
namespace {
using State=FixtureSourceState;
std::array<std::uint32_t,7> regs{};
unsigned reads=0,adc_reads=0;
bool unstable=false;
void inactive() { regs={0,1U<<28,0,0,1U<<10,0,0}; reads=adc_reads=0; }
void active() { regs={1U<<28,0,1U<<31,3U<<29,1U<<10,1U<<24,1U<<6}; reads=adc_reads=0; }
struct External {
    unsigned calls=0,fault=0;
    static FixtureEntropyEvidence check(void* p) {
        auto& self=*static_cast<External*>(p);
        FixtureEntropyEvidence e{3,true,true,true,true,true,true};
        if (++self.calls==2 && self.fault==1) ++e.lease;
        if (self.fault==2) e.exclusive_adc=false;
        if (self.calls==2 && self.fault==3) e.rf_disabled=false;
        return e;
    }
};
}
std::uint32_t fixture_mock_reg(unsigned reg) {
    ++reads;
    if (reg>=5) {
        assert(regs[0] && !regs[1]);
        ++adc_reads;
    }
    if (unstable && reads==10) return regs[reg]^ (1U<<31);
    return regs.at(reg);
}
int main() {
    inactive();
    assert(read_fixture_source_state()==State::inactive && !adc_reads);
    active();
    assert(read_fixture_source_state()==State::active && adc_reads==4);
    for (unsigned fault=0;fault<7;++fault) {
        active();
        regs[fault]^=regs[fault]?regs[fault]:(1U<<28);
        assert(read_fixture_source_state()==State::unknown);
        if (fault<2) assert(!adc_reads);
    }
    active(); unstable=true;
    assert(read_fixture_source_state()==State::unknown);
    // Explicit comparison verifies all snapshot fields, independent of read order.
    FixtureSourceSnapshot a{true,false,true,true,3,true,true,true};
    auto b=a; b.timer=false;
    assert(classify_fixture_source(a,b)==State::unknown);
    unstable=false;
    inactive();
    External e{};
    FixtureEntropyObserver observer(External::check,&e);
    auto evidence=FixtureEntropyObserver::check(&observer);
    assert(evidence.source_verified && !evidence.source_active && evidence.lease==3);
    active();
    evidence=FixtureEntropyObserver::check(&observer);
    assert(evidence.source_verified && evidence.source_active);
    for (unsigned fault=1;fault<=3;++fault) {
        active();
        External bad{0,fault};
        FixtureEntropyObserver denied(External::check,&bad);
        assert(!FixtureEntropyObserver::check(&denied).source_verified);
        if (fault==2) assert(!reads);
    }
    std::puts("TLS source register evidence: PASS (active/inactive, seven partial states, external lease)");
}
