#include "fixture_boot_store.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::management;
namespace {
using Result=FixtureStoreResult;
struct Store:FixtureBootStore {
    FixtureBootBytes persisted{},pending{};
    unsigned reads=0,writes=0,commits=0,aborts=0,fault=0;
    void abort() override { ++aborts; }
    bool read(FixtureBootBytes& out) override {
        ++reads;
        if ((reads==1 && fault==1) || (reads==2 && fault==4)) return false;
        out=persisted;
        if (reads==2 && fault==5) out[10]^=1;
        return true;
    }
    bool write(const FixtureBootBytes& next) override {
        ++writes;
        pending=next;
        return fault!=2;
    }
    bool commit() override {
        ++commits;
        if (fault!=6) persisted=pending;
        return fault!=3;
    }
};
struct Fixture {
    FixtureTrustBinding binding{};
    FixtureBootRecord initial{};
    FixtureStoreCheck evidence{};
    Store store;
    unsigned checks=0,revocation=0;
    Fixture() {
        binding.board[0]=1; binding.owner_key[0]=2; binding.generation=3;
        initial={binding,1,{9,0,0,0,0,0,0,0}};
        evidence={{binding,binding.board,true,true,true},true,true};
        assert(encode_fixture_boot(initial,store.persisted));
    }
    static FixtureStoreCheck check(void* p) {
        auto& f=*static_cast<Fixture*>(p);
        if (++f.checks==f.revocation) {
            auto bad=f.evidence;
            bad.exclusive=false;
            return bad;
        }
        return f.evidence;
    }
};
constexpr std::array<unsigned char,8> fresh{1,2,3,4,5,6,7,8};
void success() {
    Fixture f;
    FixtureTlsTrust trust(f.binding);
    FixtureBootTransaction tx(f.initial,trust,f.store,Fixture::check,&f);
    FixtureBootEpoch::BootId boot{};
    assert(tx.advance(fresh,true,boot)==Result::confirmed);
    assert(boot[7]==2 && boot[8]==1);
    assert(f.store.reads==2 && f.store.writes==1 && f.store.commits==1);
    assert(tx.advance(fresh,true,boot)==Result::denied);
    assert(boot==FixtureBootEpoch::BootId{} && f.store.writes==1);
    FixtureBootRecord next{};
    assert(decode_fixture_boot(f.store.persisted.data(),f.store.persisted.size(),next));
    assert(next.sequence==2 && next.entropy==fresh);
    // New transaction with stale independently reviewed floor must deny.
    FixtureTlsTrust other(f.binding);
    FixtureBootTransaction stale(f.initial,other,f.store,Fixture::check,&f);
    assert(stale.advance({2,3,4,5,6,7,8,9},true,boot)==Result::denied);
    assert(f.store.writes==1);
}
void io_faults() {
    for(unsigned fault=1;fault<=6;++fault) {
        Fixture f;
        f.store.fault=fault;
        FixtureTlsTrust trust(f.binding);
        FixtureBootTransaction tx(f.initial,trust,f.store,Fixture::check,&f);
        FixtureBootEpoch::BootId boot{};
        boot[0]=9;
        assert(tx.advance(fresh,true,boot)==(fault==1?Result::denied:Result::uncertain));
        assert(boot==FixtureBootEpoch::BootId{});
        assert(f.store.writes==(fault==1?0U:1U));
        const auto writes=f.store.writes,commits=f.store.commits;
        assert(tx.advance(fresh,true,boot)==Result::denied);
        assert(f.store.writes==writes && f.store.commits==commits);
        assert(!trust.check(f.evidence.identity));
        assert(f.store.aborts>=1);
    }
}
void live_faults() {
    for(unsigned check=1;check<=6;++check) {
        Fixture f;
        f.revocation=check;
        FixtureTlsTrust trust(f.binding);
        FixtureBootTransaction tx(f.initial,trust,f.store,Fixture::check,&f);
        FixtureBootEpoch::BootId boot{};
        assert(tx.advance(fresh,true,boot)==(check<=3?Result::denied:Result::uncertain));
        assert(boot==FixtureBootEpoch::BootId{});
        assert(f.store.writes==(check<=3?0U:1U));
        assert(f.store.commits==(check<=4?0U:1U));
        assert(!trust.check(f.evidence.identity));
        assert(f.store.aborts>=1);
    }
}
}
int main() {
    success(); io_faults(); live_faults();
    std::puts("TLS boot transaction: PASS (one write, commit/readback, 12 faults, stale floor)");
}
