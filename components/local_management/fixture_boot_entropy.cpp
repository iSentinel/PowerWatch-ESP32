#include "fixture_boot_entropy.hpp"
#include "esp_random.h"
#include <algorithm>

namespace powerwatch::management {
namespace {
bool plausible(const FixtureEntropyBytes& bytes) {
    return !std::all_of(bytes.begin(),bytes.end(),[&](auto byte){
        return byte==bytes.front();
    });
}
}
bool FixtureBootEntropy::live() {
    if (!check_) return false;
    const auto e=check_(context_);
    if (!e.lease || (lease_ && lease_!=e.lease) || !e.disarmed_profile ||
        !e.isolated || !e.exclusive_adc || !e.rf_disabled ||
        !e.source_active || !e.source_verified) return false;
    lease_=e.lease;
    return true;
}
bool FixtureBootEntropy::sample(const FixtureEntropyBytes& previous,FixtureEntropyBytes& out) {
    const auto prior=previous;
    out={};
    if (attempted_) return false;
    attempted_=true;
    FixtureEntropyBytes first{},second{};
    if (!live()) return false;
    esp_fill_random(first.data(),first.size());
    if (!live() || !plausible(first) || first==prior) return false;
    esp_fill_random(second.data(),second.size());
    if (!live() || !plausible(second) || second==first || second==prior) return false;
    out=second;
    return true;
}
}
