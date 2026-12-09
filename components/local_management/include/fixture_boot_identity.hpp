#pragma once
#include "fixture_board_identity.hpp"
#include "fixture_entropy_source.hpp"
#include "fixture_boot_store.hpp"

namespace powerwatch::management {
// Offline integration owner. The external observer must independently
// establish board trust, storage exclusivity and whole-boot ADC/RF isolation.
enum class FixtureBootIdentityResult { denied,entropy_failed,cleanup_uncertain,
    storage_denied,storage_uncertain,confirmed };
class FixtureBootIdentity {
public:
    using Check=FixtureBootTransaction::Check;
    FixtureBootIdentity(const FixtureBootRecord& reviewed,FixtureTlsTrust& trust,
        FixtureEntropySource& source,FixtureBootStore& store,Check check,void* context)
        :reviewed_(reviewed),trust_(trust),source_(source),store_(store),
         check_(check),context_(context) {}
    FixtureBootIdentity(const FixtureBootIdentity&)=delete;
    FixtureBootIdentity& operator=(const FixtureBootIdentity&)=delete;
    FixtureBootIdentityResult establish(FixtureBootEpoch::BootId& boot);
private:
    static FixtureStoreCheck observe(void* context);
    FixtureBootIdentityResult fail(FixtureBootIdentityResult result);
    const FixtureBootRecord reviewed_;
    FixtureTlsTrust& trust_;
    FixtureEntropySource& source_;
    FixtureBootStore& store_;
    Check check_;
    void* context_;
    bool attempted_=false;
};
}
