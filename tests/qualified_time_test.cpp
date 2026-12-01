#include "qualified_time.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace powerwatch;
namespace {
constexpr TimeAuthority authority{7,3};
constexpr std::int64_t epoch=1796083200;
TimeCheck check(std::uint64_t ms=1000) {
    return {authority,{epoch+static_cast<std::int64_t>((ms-1000)/1000),ms},true};
}
TimeEvidence evidence(std::uint64_t seq=1,std::uint64_t ms=1000) {
    return {authority,seq,check(ms).local,1000,true};
}
void admission() {
    for(unsigned fault=0;fault<10;++fault) {
        QualifiedTime clock(authority);
        auto e=evidence(); auto c=check();
        switch(fault) {
        case 0:e.verified=false;break;
        case 1:c.authorized=false;break;
        case 2:++e.authority.source;break;
        case 3:++c.authority.revision;break;
        case 4:e.sequence=0;break;
        case 5:++e.estimate.monotonic_ms;break;
        case 6:++e.uncertainty_ms;break;
        case 7:e.estimate.epoch=0;break;
        case 8:c.local.epoch=std::numeric_limits<std::int64_t>::max();break;
        case 9:c.local.epoch+=3;break;
        }
        assert(!clock.observe(e,c));
        assert(!clock.trusted(check()));
    }
    QualifiedTime disabled({});
    assert(!disabled.observe(evidence(),check()));
}
void expiry_and_revision() {
    QualifiedTime clock(authority);
    assert(!clock.trusted(check()));
    assert(clock.observe(evidence(),check()));
    assert(clock.trusted(check(300999)));
    assert(!clock.trusted(check(301000)));
    assert(!clock.observe(evidence(1,301001),check(301001)));
    assert(clock.observe(evidence(2,301002),check(301002)));
    auto revoked=check(301003); revoked.authorized=false;
    assert(!clock.trusted(revoked) && !clock.trusted(check(301004)));
    assert(clock.observe(evidence(3,301005),check(301005)));
    auto changed=check(301006); ++changed.authority.revision;
    assert(!clock.trusted(changed));
    assert(!clock.trusted(check(301007)));
    assert(clock.observe(evidence(4,301008),check(301008)));
    clock.invalidate();
    assert(!clock.trusted(check(301009)));
    assert(!clock.observe(evidence(4,301010),check(301010)));
}
void discontinuity() {
    QualifiedTime clock(authority);
    assert(clock.observe(evidence(),check()));
    auto shifted=check(2000); shifted.local.epoch+=2;
    assert(clock.trusted(shifted));
    ++shifted.local.epoch;
    assert(!clock.trusted(shifted) && !clock.trusted(check(2001)));
    assert(clock.observe(evidence(2,2002),check(2002)));
    assert(!clock.trusted(check(2001)));
    assert(!clock.observe(evidence(3,3000),check(3000)));
}
}
int main() {
    admission(); expiry_and_revision(); discontinuity();
    std::puts("Qualified time: PASS (external attestation, source/revision, replay, expiry, drift, rollback)");
}
