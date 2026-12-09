#pragma once
#include "fixture_boot_store.hpp"
#include <string_view>

namespace powerwatch::management::test {
// SDK mock only. Initial sequence 1 is independently reviewed;
// sequence 2 is returned only by the actual NVS transaction.
FixtureStoreResult advance_boot(const FixtureTrustBinding& binding,FixtureTlsTrust& trust,
    const FixtureTrustObservation& identity,std::string_view mode,FixtureBootEpoch::BootId& boot);
}
