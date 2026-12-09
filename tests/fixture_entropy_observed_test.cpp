#include "fixture_entropy_evidence.hpp"
#include "fixture_entropy_source.hpp"
#include "bootloader_random.h"
#include "esp_random.h"
#include <cassert>
#include <cstring>
#include <string_view>

using namespace powerwatch::management;
namespace {
using Result=FixtureEntropyResult;
std::string_view mode;
std::array<std::uint32_t,7> regs{0,1U<<28,0,0,1U<<10,0,0};
constexpr FixtureEntropyBytes previous{9,8,7,6,5,4,3,2};
unsigned enables=0,disables=0,rng_reads=0,external_reads=0,adc_reads=0;
FixtureEntropyEvidence external(void*) {
    ++external_reads;
    FixtureEntropyEvidence e{9,true,true,true,true,false,false};
    if (mode=="before" || (mode=="during" && external_reads==4) ||
        (mode=="after" && disables)) e.exclusive_adc=false;
    return e;
}
}
std::uint32_t fixture_mock_reg(unsigned reg) {
    if (reg>=5) {
        assert(regs[0] && !regs[1]);
        ++adc_reads;
    }
    return regs.at(reg);
}
void bootloader_random_enable() {
    ++enables;
    regs={1U<<28,0,1U<<31,3U<<29,1U<<10,1U<<24,1U<<6};
    if (mode=="reset") regs[1]=1U<<28;
    if (mode=="partial") regs[5]=0;
}
void bootloader_random_disable() {
    ++disables;
    regs={0,1U<<28,0,0,1U<<10,0,0};
    if (mode=="cleanup") regs[2]=1U<<31;
}
void esp_fill_random(void* out,std::size_t size) {
    assert(regs[0] && !regs[1] && regs[5] && size==8);
    const FixtureEntropyBytes bytes=++rng_reads==1?
        FixtureEntropyBytes{1,2,3,4,5,6,7,8}:FixtureEntropyBytes{8,7,6,5,4,3,2,1};
    if (mode=="rng") std::memset(out,0,size);
    else std::memcpy(out,bytes.data(),size);
}
int main(int argc,char** argv) {
    assert(argc==2);
    mode=argv[1];
    if (mode=="initial") regs[2]=1U<<31;
    FixtureEntropyObserver observer(external,nullptr);
    FixtureEntropySource owner(FixtureEntropyObserver::check,&observer);
    auto out=previous;
    auto expected=Result::sampled;
    if (mode=="before" || mode=="initial") expected=Result::denied;
    else if (mode=="cleanup" || mode=="after") expected=Result::cleanup_uncertain;
    else if (mode=="reset" || mode=="partial" || mode=="during" || mode=="rng")
        expected=Result::failed;
    else assert(mode=="valid");
    assert(owner.sample(previous,out)==expected);
    if (expected==Result::sampled) {
        const FixtureEntropyBytes wanted{8,7,6,5,4,3,2,1};
        assert(out==wanted && rng_reads==2 && external_reads==10);
    } else assert(out==FixtureEntropyBytes{});
    if (expected==Result::denied) assert(!enables && !disables && !rng_reads);
    else {
        assert(enables==1 && disables==1);
        FixtureEntropySource other(FixtureEntropyObserver::check,&observer);
        assert(other.sample(previous,out)==Result::denied && enables==1);
    }
    if (mode=="reset") assert(!adc_reads && !rng_reads);
    if (mode=="partial" || mode=="during") assert(!rng_reads);
    assert(owner.sample(previous,out)==Result::denied);
}
