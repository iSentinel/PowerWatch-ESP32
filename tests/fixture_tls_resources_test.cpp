#include "fixture_tls_resources.hpp"
#include "resource_probe.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
using namespace powerwatch::management;
namespace {
unsigned calls=0;
ResourceProbe next{true,50000,40000,30000,100000,90000,1024,100};
ResourceProbe probe(void*) { ++calls; return next; }
}
int main() {
    FixtureTlsResources none;
    none.capture(FixtureResourcePhase::before_setup);
    assert(!none.observations()[0].attempted);
    FixtureTlsResources r(probe);
    r.capture(FixtureResourcePhase::before_setup);
    r.capture(FixtureResourcePhase::before_setup);
    r.capture(FixtureResourcePhase::count);
    assert(calls==1 && r.observations()[0].sample.available);
    next.internal_largest=50001;
    r.capture(FixtureResourcePhase::after_setup);
    assert(r.observations()[1].attempted && !r.observations()[1].sample.available);
    next.internal_largest=30000;
    next.capture_us=10001;
    r.capture(FixtureResourcePhase::before_handshake);
    assert(r.observations()[2].attempted && !r.observations()[2].sample.available);
    next.capture_us=100;
    next.available=false;
    r.capture(FixtureResourcePhase::after_tls_release);
    assert(r.observations()[3].attempted && !r.observations()[3].sample.available);
    next.available=true;
    next.main_stack_min=0;
    r.capture(FixtureResourcePhase::after_cleanup);
    assert(calls==5 && r.observations()[4].sample.available);
    assert(!r.observations()[4].sample.main_stack_min);
    std::puts("TLS resource evidence: PASS (five slots, unavailable, duplicate, zero stack)");
}
