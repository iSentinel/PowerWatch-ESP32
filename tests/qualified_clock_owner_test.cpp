#include "qualified_clock_owner.hpp"
#include <cassert>
#include <cstdio>
#include <thread>

using namespace powerwatch;
namespace {
constexpr TimeAuthority authority{7,3};
constexpr std::int64_t epoch=1796083200;
TimeCheck check(std::uint64_t ms=0) {
    return {authority,{epoch+static_cast<std::int64_t>(ms/1000),ms},true};
}
auto at(std::uint64_t ms) {
    return [ms](TimeCheck& out) { out=check(ms); return true; };
}
TimeEvidence evidence(std::uint64_t seq=1,std::uint64_t ms=0) {
    return {authority,seq,check(ms).local,500,true};
}
void lifecycle() {
    QualifiedClockOwner disabled(authority), invalid({},true);
    assert(!disabled.observe(evidence(),at(0)) && !invalid.trusted(at(0)));
    QualifiedClockOwner owner(authority,true);
    assert(!owner.trusted(at(0)) && owner.observe(evidence(),at(0)));
    assert(owner.trusted(at(299999)) && !owner.trusted(at(300000)));
    assert(!owner.observe(evidence(1,300001),at(300001)));
    assert(owner.observe(evidence(2,300002),at(300002)));
    assert(!owner.trusted([](TimeCheck&){return false;}));
    assert(!owner.trusted(at(300003)));
    assert(owner.observe(evidence(3,300004),at(300004)));
    assert(!owner.trusted([&](TimeCheck& out) {
        out=check(300005);
        owner.revoke();
        return true;
    }));
    assert(owner.revoked() && !owner.observe(evidence(4,300006),at(300006)));
}
void contention() {
    QualifiedClockOwner owner(authority,true);
    assert(owner.observe(evidence(),at(0)));
    std::atomic_bool entered{false}, release{false};
    std::thread reader([&] {
        assert(!owner.trusted([&](TimeCheck& out) {
            entered.store(true);
            while (!release.load()) std::this_thread::yield();
            out=check(1000);
            return true;
        }));
    });
    while (!entered.load()) std::this_thread::yield();
    unsigned reads=0;
    auto forbidden=[&](TimeCheck&) { ++reads; return true; };
    assert(!owner.trusted(forbidden));
    assert(!owner.observe(evidence(2,1000),forbidden));
    const ExternalTimeSample sample{authority,2,epoch*1000,0,250,true};
    assert(!owner.observe_sample(sample,forbidden));
    assert(reads==0);
    owner.revoke();
    release.store(true);
    reader.join();
    assert(!owner.trusted(forbidden) && reads==0);
}
void recovery() {
    QualifiedClockOwner owner(authority,true);
    assert(owner.observe(evidence(),at(0)));
    assert(!owner.trusted([](TimeCheck& out) {
        out=check(1000); ++out.authority.revision; return true;
    }));
    assert(!owner.trusted(at(1001)));
    assert(owner.observe(evidence(2,1002),at(1002)));
    assert(owner.trusted(at(1003)));
    assert(!owner.trusted(at(1002)));
    assert(!owner.observe(evidence(3,2000),at(2000)));
}
}
int main() {
    lifecycle(); contention(); recovery();
    std::puts("Qualified clock owner: PASS (opt-in, expiry, contention, revocation, recovery, rollback)");
}
