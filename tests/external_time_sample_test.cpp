#include "external_time_sample.hpp"
#include "qualified_clock_owner.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
namespace {
constexpr TimeAuthority auth{7,3};
constexpr std::int64_t epoch=1796083200;
ExternalTimeSample sample() {return {auth,1,epoch*1000,1000,250,true};}
TimeCheck check() {return {auth,{epoch+1,1750},true};}
void alignment() {
    TimeEvidence out{};
    auto e=sample(); auto c=check();
    assert(align_time_evidence(e,c,out));
    assert(out.estimate.epoch==epoch+1 && out.estimate.monotonic_ms==1750);
    assert(out.uncertainty_ms==502 && out.sequence==1 && out.verified);
    QualifiedClockOwner owner(auth,true);
    auto read=[&](TimeCheck& now){now=c; return true;};
    assert(owner.observe(out,read) && owner.trusted(read));
    assert(!owner.observe(out,read)); // replay revokes visibility
    assert(!owner.trusted(read));
    e.sequence=2; c.local.monotonic_ms=2000;
    assert(align_time_evidence(e,c,out) && out.uncertainty_ms==252);
    assert(owner.observe(out,read));
}
void owner_ingress() {
    QualifiedClockOwner owner(auth,true);
    auto e=sample(); auto c=check();
    unsigned reads=0;
    auto read=[&](TimeCheck& out) {
        out=c;
        ++reads;
        return true;
    };
    assert(owner.observe_sample(e,read) && reads==1);
    c.local.monotonic_ms=1760;
    assert(owner.trusted(read));
    e.sequence=2; e.verified=false;
    assert(!owner.observe_sample(e,read) && !owner.trusted(read));
    e.verified=true;
    assert(owner.observe_sample(e,read));
    assert(!owner.observe_sample(e,read) && !owner.trusted(read));
    e.sequence=3;
    assert(owner.observe_sample(e,read));
    assert(!owner.observe_sample(e,[](TimeCheck&){return false;}));
    assert(!owner.trusted(read));
    e.sequence=4;
    assert(owner.observe_sample(e,read));
    e.sequence=5;
    assert(!owner.observe_sample(e,[&](TimeCheck& out) {
        out=c;
        owner.revoke();
        return true;
    }));
    const auto before=reads;
    assert(!owner.observe_sample(e,read) && reads==before);
    QualifiedClockOwner disabled(auth);
    assert(!disabled.observe_sample(e,read) && reads==before);
}
void faults() {
    for (unsigned fault=0;fault<15;++fault) {
        auto e=sample(); auto c=check();
        switch (fault) {
        case 0:e.verified=false;break;
        case 1:c.authorized=false;break;
        case 2:e.authority.source=0;break;
        case 3:++c.authority.revision;break;
        case 4:e.sequence=0;break;
        case 5:e.epoch_ms=ClockPolicy::earliest*1000-1;break;
        case 6:e.epoch_ms=ClockPolicy::latest*1000-200;break;
        case 7:e.captured_ms=1751;break;
        case 8:c.local.monotonic_ms=2001;break;
        case 9:e.uncertainty_ms=1001;break;
        case 10:e.uncertainty_ms=749;break; // 749+250+2=1001
        case 11:c.local.epoch=epoch+4;break;
        case 12:c.local.epoch=0;break;
        case 13:c.local.monotonic_ms=std::numeric_limits<std::uint64_t>::max();break;
        case 14:e.epoch_ms=std::numeric_limits<std::int64_t>::max();break;
        }
        TimeEvidence out{auth,99,{epoch,42},0,true};
        assert(!align_time_evidence(e,c,out) && !out.verified && !out.sequence);
    }
}
void edges() {
    auto e=sample(); auto c=check(); TimeEvidence out{};
    e.uncertainty_ms=748;
    assert(align_time_evidence(e,c,out) && out.uncertainty_ms==1000);
    e=sample(); c.local.monotonic_ms=e.captured_ms;
    assert(align_time_evidence(e,c,out) && out.uncertainty_ms==251);
    c.local.monotonic_ms=1500;
    assert(align_time_evidence(e,c,out) && out.estimate.epoch==epoch+1 &&
           out.uncertainty_ms==752);
}
}
int main() {
    alignment(); faults(); edges(); owner_ingress();
    std::puts("External time alignment: PASS (verified source, projection, uncertainty, replay, bounds)");
}
