#include "fixture_boot_entropy.hpp"
#include "esp_random.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace powerwatch::management;
namespace {
constexpr FixtureEntropyBytes previous{9,8,7,6,5,4,3,2};
constexpr FixtureEntropyBytes first{1,2,3,4,5,6,7,8};
constexpr FixtureEntropyBytes second{8,7,6,5,4,3,2,1};
unsigned calls=0,rng_fault=0;
struct Evidence {
    unsigned reads=0,at=0,fault=0;
    static FixtureEntropyEvidence check(void* context) {
        auto& f=*static_cast<Evidence*>(context);
        FixtureEntropyEvidence result{7,true,true,true,true,true,true};
        if (++f.reads==f.at) {
            switch (f.fault) {
            case 0: result.lease=0; break;
            case 1: result.disarmed_profile=false; break;
            case 2: result.isolated=false; break;
            case 3: result.exclusive_adc=false; break;
            case 4: result.rf_disabled=false; break;
            case 5: result.source_active=false; break;
            case 6: result.source_verified=false; break;
            case 7: result.lease=8; break;
            }
        }
        return result;
    }
};
}
void esp_fill_random(void* out,std::size_t size) {
    assert(size==8);
    ++calls;
    auto bytes=calls==1?first:second;
    if (rng_fault==1 && calls==1) bytes={};
    if (rng_fault==2 && calls==1) bytes=previous;
    if (rng_fault==3 && calls==2) bytes=first;
    if (rng_fault==4 && calls==2) bytes=previous;
    if (rng_fault==5 && calls==2) bytes.fill(0xff);
    if (rng_fault==6 && calls==2) bytes.fill(0x42);
    std::memcpy(out,bytes.data(),size);
}
namespace {
void success() {
    calls=0;
    Evidence evidence;
    FixtureBootEntropy sampler(Evidence::check,&evidence);
    auto output=previous;
    assert(sampler.sample(output,output) && output==second);
    assert(calls==2 && evidence.reads==3);
    assert(!sampler.sample(previous,output) && output==FixtureEntropyBytes{} && calls==2);
    FixtureBootEntropy absent(nullptr,nullptr);
    assert(!absent.sample(previous,output) && calls==2);
}
void live_faults() {
    for (unsigned at=1;at<=3;++at) {
        for (unsigned fault=0;fault<(at==1?7U:8U);++fault) {
            calls=0;
            Evidence evidence{0,at,fault};
            FixtureBootEntropy sampler(Evidence::check,&evidence);
            auto output=previous;
            assert(!sampler.sample(previous,output));
            assert(output==FixtureEntropyBytes{} && calls==at-1);
            assert(!sampler.sample(previous,output) && calls==at-1);
        }
    }
}
void random_faults() {
    for (rng_fault=1;rng_fault<=6;++rng_fault) {
        calls=0;
        Evidence evidence;
        FixtureBootEntropy sampler(Evidence::check,&evidence);
        auto output=previous;
        assert(!sampler.sample(previous,output) && output==FixtureEntropyBytes{});
        const auto count=calls;
        assert(count==(rng_fault<=2?1U:2U));
        assert(!sampler.sample(previous,output) && calls==count);
    }
    rng_fault=0;
}
}
int main() {
    success(); live_faults(); random_faults();
    std::puts("TLS boot entropy adapter: PASS (23 lease faults, 6 RNG sanity faults, one attempt)");
}
