#include "fixture_boot_store.hpp"

namespace powerwatch::management {
bool FixtureBootTransaction::live() {
    if (!check_) return false;
    evidence_=check_(context_);
    return evidence_.exclusive && evidence_.storage_verified &&
        trust_.check(evidence_.identity);
}
FixtureStoreResult FixtureBootTransaction::fail(FixtureStoreResult result) {
    epoch_.close();
    trust_.revoke();
    store_.abort();
    return result;
}
FixtureStoreResult FixtureBootTransaction::advance(
    const std::array<unsigned char,8>& entropy,bool entropy_qualified,
    FixtureBootEpoch::BootId& boot) {
    boot={};
    if (attempted_) return fail(FixtureStoreResult::denied);
    attempted_=true;
    FixtureBootBytes current{},next{},receipt{};
    FixtureBootRecord record{},proposal{},readback{};
    if (!live() || !store_.read(current) || !live() ||
        !decode_fixture_boot(current.data(),current.size(),record) ||
        !epoch_.prepare({record,true,evidence_.storage_verified,evidence_.exclusive},
            evidence_.identity,entropy,entropy_qualified,proposal) ||
        !encode_fixture_boot(proposal,next) || !live())
        return fail(FixtureStoreResult::denied);
    // From the first write call, failure may have modified persistent state.
    if (!store_.write(next) || !live() || !store_.commit() || !live() ||
        !store_.read(receipt) || !live() || receipt!=next ||
        !decode_fixture_boot(receipt.data(),receipt.size(),readback) ||
        !epoch_.confirm({readback,true,evidence_.storage_verified,evidence_.exclusive},
            evidence_.identity,true,boot))
        return fail(FixtureStoreResult::uncertain);
    return FixtureStoreResult::confirmed;
}
}
