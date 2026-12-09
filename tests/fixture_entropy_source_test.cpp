#include "fixture_entropy_source.hpp"
#include "bootloader_random.h"
#include "esp_random.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string_view>
#include <thread>

using namespace powerwatch::management;
namespace {
using Result=FixtureEntropyResult;
constexpr FixtureEntropyBytes previous{9,8,7,6,5,4,3,2};
constexpr FixtureEntropyBytes first{1,2,3,4,5,6,7,8};
constexpr FixtureEntropyBytes second{8,7,6,5,4,3,2,1};
bool active=false,stuck=false,constant=false;
unsigned enables=0,disables=0,reads=0;
void reset() {
    active=stuck=constant=false;
    enables=disables=reads=0;
}
struct Evidence {
    unsigned calls=0,at=0,fault=0;
    bool rival=false;
    static FixtureEntropyEvidence check(void* context) {
        auto& f=*static_cast<Evidence*>(context);
        FixtureEntropyEvidence e{5,true,true,true,true,active,true};
        ++f.calls;
        if (f.rival && f.calls==2) {
            std::thread contender([] {
                Evidence input;
                FixtureEntropySource source(check,&input);
                FixtureEntropyBytes out{};
                assert(source.sample(previous,out)==Result::denied && !input.calls);
            });
            contender.join();
        }
        if (f.calls==f.at) {
            switch (f.fault) {
            case 0: e.lease=0; break;
            case 1: e.disarmed_profile=false; break;
            case 2: e.isolated=false; break;
            case 3: e.exclusive_adc=false; break;
            case 4: e.rf_disabled=false; break;
            case 5: e.source_verified=false; break;
            case 6: e.source_active=!e.source_active; break;
            case 7: e.lease=6; break;
            }
        }
        return e;
    }
};
}
void bootloader_random_enable() { assert(!active); ++enables; active=true; }
void bootloader_random_disable() { assert(active); ++disables; if (!stuck) active=false; }
void esp_fill_random(void* out,std::size_t size) {
    assert(active && size==8);
    const auto bytes=++reads==1?first:second;
    if (constant) std::memset(out,0,size);
    else std::memcpy(out,bytes.data(),size);
}
namespace {
void success() {
    reset();
    Evidence e{};
    e.rival=true;
    FixtureEntropySource source(Evidence::check,&e);
    auto out=previous;
    assert(source.sample(out,out)==Result::sampled && out==second);
    assert(enables==1 && disables==1 && reads==2 && e.calls==5 && !active);
    assert(source.sample(previous,out)==Result::denied && out==FixtureEntropyBytes{});
    Evidence later;
    FixtureEntropySource next(Evidence::check,&later);
    assert(next.sample(previous,out)==Result::denied && !later.calls);
    assert(enables==1 && disables==1);
}
void fault_case(unsigned at,unsigned fault) {
    reset();
    Evidence e{0,at,fault,false};
    FixtureEntropySource source(Evidence::check,&e);
    auto out=previous;
    const auto expected=at==1?Result::denied:
        at==5?Result::cleanup_uncertain:Result::failed;
    assert(source.sample(previous,out)==expected && out==FixtureEntropyBytes{});
    assert(enables==(at==1?0U:1U) && disables==enables && !active);
    assert(source.sample(previous,out)==Result::denied);
    if (at!=1) {
        Evidence later;
        FixtureEntropySource next(Evidence::check,&later);
        assert(next.sample(previous,out)==Result::denied && !later.calls);
    }
    assert(enables==disables);
}
void cleanup_fault(bool stuck_source) {
    reset();
    stuck=stuck_source;
    constant=!stuck_source;
    Evidence e{};
    FixtureEntropySource source(Evidence::check,&e);
    FixtureEntropyBytes out{};
    assert(source.sample(previous,out)==(stuck?Result::cleanup_uncertain:Result::failed));
    assert(out==FixtureEntropyBytes{} && enables==1 && disables==1);
    assert(active==stuck);
    Evidence later;
    FixtureEntropySource next(Evidence::check,&later);
    assert(next.sample(previous,out)==Result::denied && !later.calls);
    FixtureEntropySource absent(nullptr,nullptr);
    assert(absent.sample(previous,out)==Result::denied);
}
}
int main(int argc,char** argv) {
    assert(argc>=2);
    const std::string_view mode=argv[1];
    if (mode=="success") success();
    else if (mode=="fault") {
        assert(argc==4);
        fault_case(static_cast<unsigned>(std::strtoul(argv[2],nullptr,10)),
                   static_cast<unsigned>(std::strtoul(argv[3],nullptr,10)));
    } else if (mode=="rng") cleanup_fault(false);
    else if (mode=="cleanup") cleanup_fault(true);
    else assert(false);
}
