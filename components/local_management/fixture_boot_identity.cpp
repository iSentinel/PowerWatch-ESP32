#include "fixture_boot_identity.hpp"

namespace powerwatch::management {
FixtureStoreCheck FixtureBootIdentity::observe(void* context) {
    auto& self=*static_cast<FixtureBootIdentity*>(context);
    if (!self.check_) return {};
    auto e=self.check_(self.context_);
    FixtureBoardId board{};
    if (!e.exclusive || !e.storage_verified ||
        !(e.identity.stored==self.reviewed_.trust) ||
        !read_fixture_board_id(board) || board!=self.reviewed_.trust.board ||
        board!=e.identity.observed_board || !self.trust_.check(e.identity)) {
        self.trust_.revoke();
        return {};
    }
    return e;
}
FixtureBootIdentityResult FixtureBootIdentity::fail(FixtureBootIdentityResult result) {
    trust_.revoke();
    store_.abort();
    return result;
}
FixtureBootIdentityResult FixtureBootIdentity::establish(FixtureBootEpoch::BootId& boot) {
    using Result=FixtureBootIdentityResult;
    boot={};
    if (attempted_) return fail(Result::denied);
    attempted_=true;
    FixtureBootBytes validated{};
    if (!encode_fixture_boot(reviewed_,validated) || !observe(this).exclusive)
        return fail(Result::denied);
    FixtureEntropyBytes entropy{};
    const auto sampled=source_.sample(reviewed_.entropy,entropy);
    if (sampled==FixtureEntropyResult::cleanup_uncertain) return fail(Result::cleanup_uncertain);
    if (sampled!=FixtureEntropyResult::sampled) return fail(Result::entropy_failed);
    FixtureBootTransaction tx(reviewed_,trust_,store_,observe,this);
    // The transaction re-observes board identity before and after every I/O.
    const auto result=tx.advance(entropy,true,boot);
    if (result==FixtureStoreResult::confirmed) return Result::confirmed;
    // Transaction already revoked trust and released the backend.
    return result==FixtureStoreResult::uncertain?Result::storage_uncertain:Result::storage_denied;
}
}
