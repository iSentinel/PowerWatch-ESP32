#include "fixture_boot_epoch.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::management;
namespace {
struct Fixture {
    FixtureTrustBinding binding{};
    FixtureBootRecord current{};
    FixtureTrustObservation identity{};
    std::array<unsigned char,8> fresh{1,2,3,4,5,6,7,8};
    Fixture() {
        binding.board[0]=1; binding.owner_key[0]=2; binding.generation=3;
        current={binding,255,{9,8,7,6,5,4,3,2}};
        identity={binding,binding.board,true,true,true};
    }
    FixtureBootObservation observed() const { return {current,true,true,true}; }
};
void success() {
    Fixture f;
    FixtureTlsTrust trust(f.binding);
    FixtureBootEpoch epoch(f.current,trust);
    FixtureBootRecord proposal{};
    FixtureBootEpoch::BootId boot{};
    assert(epoch.prepare(f.observed(),f.identity,f.fresh,true,proposal));
    assert(proposal.sequence==256 && proposal.entropy==f.fresh);
    assert(epoch.confirm({proposal,true,true,true},f.identity,true,boot));
    const FixtureBootEpoch::BootId expected{0,0,0,0,0,0,1,0,1,2,3,4,5,6,7,8};
    assert(boot==expected);
    assert(!epoch.confirm({proposal,true,true,true},f.identity,true,boot));
    assert(boot==FixtureBootEpoch::BootId{});
    FixtureBootEpoch later(proposal,trust);
    assert(!later.prepare(f.observed(),f.identity,f.fresh,true,f.current));
}
void prepare_faults() {
    for (unsigned fault=0;fault<11;++fault) {
        Fixture f;
        if (fault==0) f.current.sequence=std::numeric_limits<std::uint64_t>::max();
        if (fault==1) f.current.entropy={};
        if (fault==2) f.fresh=f.current.entropy;
        if (fault==3) f.fresh={};
        auto observation=f.observed();
        if (fault==4) observation.present=false;
        if (fault==5) observation.storage_verified=false;
        if (fault==6) observation.exclusive=false;
        if (fault==7) --observation.stored.sequence;
        if (fault==8) ++observation.stored.trust.generation;
        if (fault==9) f.identity.identity_verified=false;
        FixtureTlsTrust trust(f.binding);
        FixtureBootEpoch epoch(f.current,trust);
        FixtureBootRecord proposal=f.current;
        assert(!epoch.prepare(observation,f.identity,f.fresh,fault!=10,proposal));
        assert(proposal==FixtureBootRecord{});
        assert(!epoch.prepare(f.observed(),f.identity,f.fresh,true,proposal));
    }
}
void receipt_faults() {
    for (unsigned fault=0;fault<8;++fault) {
        Fixture f;
        FixtureTlsTrust trust(f.binding);
        FixtureBootEpoch epoch(f.current,trust);
        FixtureBootRecord proposal{};
        assert(epoch.prepare(f.observed(),f.identity,f.fresh,true,proposal));
        FixtureBootObservation receipt{proposal,true,true,true};
        if (fault==0) receipt.stored=f.current;
        if (fault==1) ++receipt.stored.sequence;
        if (fault==2) ++receipt.stored.entropy[0];
        if (fault==3) receipt.present=false;
        if (fault==4) receipt.storage_verified=false;
        if (fault==5) receipt.exclusive=false;
        if (fault==6) f.identity.identity_verified=false;
        FixtureBootEpoch::BootId boot{};
        boot[0]=1;
        assert(!epoch.confirm(receipt,f.identity,fault!=7,boot));
        assert(boot==FixtureBootEpoch::BootId{});
        assert(!epoch.confirm({proposal,true,true,true},f.identity,true,boot));
    }
}
void initialization_boundary() {
    Fixture f;
    f.current={f.binding,0,{}};
    FixtureTlsTrust trust(f.binding);
    FixtureBootEpoch epoch(f.current,trust);
    FixtureBootRecord proposal{};
    assert(epoch.prepare(f.observed(),f.identity,f.fresh,true,proposal));
    assert(proposal.sequence==1);
    FixtureBootEpoch::BootId boot{};
    assert(epoch.confirm({proposal,true,true,true},f.identity,true,boot));
    assert(boot[7]==1);
}
}
int main() {
    success(); prepare_faults(); receipt_faults(); initialization_boundary();
    std::puts("TLS boot epoch policy: PASS (exact receipt, rollback, uncertain commit, overflow)");
}
