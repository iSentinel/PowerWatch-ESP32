#pragma once
#include <array>
#include <cstdint>

namespace powerwatch::management {
// Evidence is supplied by an independently qualified exclusive owner.
// A true flag does not itself prove physical entropy or ADC ownership.
struct FixtureEntropyEvidence {
    std::uint64_t lease=0;
    bool disarmed_profile=false,isolated=false,exclusive_adc=false;
    bool rf_disabled=false,source_active=false,source_verified=false;
};
using FixtureEntropyBytes=std::array<unsigned char,8>;
class FixtureBootEntropy {
public:
    using Check=FixtureEntropyEvidence (*)(void*);
    FixtureBootEntropy(Check check,void* context):check_(check),context_(context) {}
    FixtureBootEntropy(const FixtureBootEntropy&)=delete;
    FixtureBootEntropy& operator=(const FixtureBootEntropy&)=delete;
    // The caller owns the source lease and must disable it afterwards.
    // A result is conditional evidence, not a statistical entropy test.
    bool sample(const FixtureEntropyBytes& previous,FixtureEntropyBytes& out);
private:
    bool live();
    Check check_;
    void* context_;
    std::uint64_t lease_=0;
    bool attempted_=false;
};
}
