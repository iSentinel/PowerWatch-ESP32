#include "fixture_tls_admission.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
using namespace powerwatch::management;

namespace {
constexpr TimeAuthority authority{2,1};
FixtureApproval plan() {
    FixtureApproval p{};
    p.plan[0]=1; p.root[0]=2; p.leaf[0]=3; p.commit[0]=4;
    p.board[0]=5; p.boot[0]=6;
    p.port=8443; p.not_before_ms=1000; p.expires_ms=61000;
    return p;
}
struct Fixture {
    FixtureApproval expected=plan();
    QualifiedTime clock{authority};
    FixtureAdmissionCheck check{expected.board,expected.boot,true,true,true,
        {authority,{1796083200,1000},true}};
    Fixture() { assert(clock.observe({authority,1,check.time.local,100,true},check.time)); }
};
void success_and_consumption() {
    Fixture f;
    FixtureTlsAdmission gate(f.expected,f.clock);
    assert(gate.begin(f.expected,f.check));
    assert(gate.live(f.check));
    assert(!gate.begin(f.expected,f.check));
    assert(!gate.live(f.check));
    FixtureTlsAdmission closed(f.expected,f.clock);
    closed.close();
    assert(!closed.begin(f.expected,f.check));
    FixtureTlsAdmission unused(f.expected,f.clock);
    assert(!unused.live(f.check));
    assert(!unused.begin(f.expected,f.check));
}
void mismatched_plan() {
    for (unsigned fault=0;fault<9;++fault) {
        Fixture f;
        auto proposed=f.expected;
        if (fault==0) ++proposed.plan[0];
        if (fault==1) ++proposed.root[0];
        if (fault==2) ++proposed.leaf[0];
        if (fault==3) ++proposed.commit[0];
        if (fault==4) ++proposed.board[0];
        if (fault==5) ++proposed.boot[0];
        if (fault==6) ++proposed.port;
        if (fault==7) ++proposed.not_before_ms;
        if (fault==8) --proposed.expires_ms;
        FixtureTlsAdmission gate(f.expected,f.clock);
        assert(!gate.begin(proposed,f.check));
        assert(!gate.begin(f.expected,f.check));
    }
}
void malformed_plan() {
    for (unsigned fault=0;fault<10;++fault) {
        Fixture f;
        auto& p=f.expected;
        if (fault==0) p.plan={};
        if (fault==1) p.root={};
        if (fault==2) p.leaf=p.root;
        if (fault==3) p.leaf={};
        if (fault==4) p.commit={};
        if (fault==5) p.board={};
        if (fault==6) p.boot={};
        if (fault==7) p.port=1023;
        if (fault==8) p.expires_ms=p.not_before_ms;
        if (fault==9) ++p.expires_ms;
        FixtureTlsAdmission gate(p,f.clock);
        assert(!gate.begin(p,f.check));
    }
}
void revoked() {
    for (unsigned fault=0;fault<9;++fault) {
        Fixture f;
        FixtureTlsAdmission gate(f.expected,f.clock);
        assert(gate.begin(f.expected,f.check));
        if (fault==0) f.check.approval_verified=false;
        if (fault==1) f.check.isolated=false;
        if (fault==2) f.check.disarmed_profile=false;
        if (fault==3) ++f.check.board[0];
        if (fault==4) ++f.check.boot[0];
        if (fault==5) --f.check.time.local.monotonic_ms;
        if (fault==6) f.check.time.local.monotonic_ms=f.expected.expires_ms;
        if (fault==7) f.clock.invalidate();
        if (fault==8) f.check.time.authorized=false;
        assert(!gate.live(f.check));
        f.check.approval_verified=true;
        f.check.isolated=true;
        f.check.disarmed_profile=true;
        assert(!gate.live(f.check));
        assert(!gate.begin(f.expected,f.check));
    }
}
void window_boundary() {
    Fixture f;
    FixtureTlsAdmission gate(f.expected,f.clock);
    assert(gate.begin(f.expected,f.check));
    f.check.time.local.monotonic_ms=60999;
    f.check.time.local.epoch+=59;
    assert(gate.live(f.check));
    ++f.check.time.local.monotonic_ms;
    ++f.check.time.local.epoch;
    assert(!gate.live(f.check));
}
}
int main() {
    success_and_consumption(); mismatched_plan(); malformed_plan();
    revoked(); window_boundary();
    std::puts("TLS fixture admission policy: PASS (identity, one attempt, revocation, window)");
}
