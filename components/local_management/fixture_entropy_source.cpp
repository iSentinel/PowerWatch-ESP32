#include "fixture_entropy_source.hpp"
#include "bootloader_random.h"
#include <atomic>

namespace powerwatch::management {
namespace {
std::atomic_bool occupied{false};
struct Lease {
    bool consumed=false;
    ~Lease() { if (!consumed) occupied.store(false); }
};
struct Source {
    Source() { bootloader_random_enable(); }
    ~Source() { bootloader_random_disable(); }
    Source(const Source&)=delete;
    Source& operator=(const Source&)=delete;
};
}
bool FixtureEntropySource::valid(const FixtureEntropyEvidence& e,bool active) const {
    return lease_ && e.lease==lease_ && e.disarmed_profile && e.isolated &&
        e.exclusive_adc && e.rf_disabled && e.source_verified && e.source_active==active;
}
FixtureEntropyEvidence FixtureEntropySource::observe(void* context) {
    auto& self=*static_cast<FixtureEntropySource*>(context);
    const auto e=self.check_(self.context_);
    return self.valid(e,true)?e:FixtureEntropyEvidence{};
}
FixtureEntropyResult FixtureEntropySource::sample(
    const FixtureEntropyBytes& previous,FixtureEntropyBytes& out) {
    const auto prior=previous;
    out={};
    if (attempted_) return FixtureEntropyResult::denied;
    attempted_=true;
    bool expected=false;
    if (!check_ || !occupied.compare_exchange_strong(expected,true))
        return FixtureEntropyResult::denied;
    Lease lease;
    const auto initial=check_(context_);
    lease_=initial.lease;
    if (!valid(initial,false)) return FixtureEntropyResult::denied;
    // Permanently consume the boot activation before the first SDK call.
    lease.consumed=true;
    FixtureEntropyBytes candidate{};
    bool sampled=false;
    {
        const Source source;
        FixtureBootEntropy sampler(observe,this);
        sampled=sampler.sample(prior,candidate);
    }
    if (!valid(check_(context_),false)) return FixtureEntropyResult::cleanup_uncertain;
    if (!sampled) return FixtureEntropyResult::failed;
    out=candidate;
    return FixtureEntropyResult::sampled;
}
}
