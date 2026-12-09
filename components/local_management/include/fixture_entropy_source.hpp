#pragma once
#include "fixture_boot_entropy.hpp"

namespace powerwatch::management {
// One SDK activation per process/boot. External evidence must establish whole-boot
// exclusive ADC/RF ownership and independently observe source state.
// SDK disable is not full register restoration; no subsequent ADC/RF use.
enum class FixtureEntropyResult { denied,failed,cleanup_uncertain,sampled };
class FixtureEntropySource {
public:
    using Check=FixtureBootEntropy::Check;
    FixtureEntropySource(Check check,void* context):check_(check),context_(context) {}
    FixtureEntropySource(const FixtureEntropySource&)=delete;
    FixtureEntropySource& operator=(const FixtureEntropySource&)=delete;
    FixtureEntropyResult sample(const FixtureEntropyBytes& previous,FixtureEntropyBytes& out);
private:
    static FixtureEntropyEvidence observe(void* context);
    bool valid(const FixtureEntropyEvidence& e,bool active) const;
    Check check_;
    void* context_;
    std::uint64_t lease_=0;
    bool attempted_=false;
};
}
