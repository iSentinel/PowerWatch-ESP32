#include "fixture_boot_identity.hpp"
#include "esp_chip_info.h"
#include "esp_mac.h"
#include "bootloader_random.h"
#include "esp_random.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string_view>
using namespace powerwatch::management;
namespace {
using Result=FixtureBootIdentityResult;
constexpr FixtureBoardId board{0x11,0xe2,0x20,0x11,0xe9,0x57,0x64,0xe7,
    0x06,0xf1,0x5a,0x6c,0x3b,0x21,0x14,0x0d};
constexpr FixtureEntropyBytes prior{9,8,7,6,5,4,3,2};
std::string_view mode;
bool active=false;
unsigned enables=0,disables=0,random_reads=0,mac_reads=0;
struct Store:FixtureBootStore {
    FixtureBootBytes bytes{},pending{};
    unsigned reads=0,writes=0,commits=0,aborts=0;
    bool read(FixtureBootBytes& out) override {
        ++reads;
        out=bytes;
        if (mode=="readback" && reads==2) out[10]^=1;
        return true;
    }
    bool write(const FixtureBootBytes& next) override {
        assert(!active);
        ++writes;
        pending=next;
        return mode!="write";
    }
    bool commit() override {
        ++commits;
        bytes=pending;
        return true;
    }
    void abort() override { ++aborts; }
};
struct Input {
    FixtureStoreCheck store{};
    static FixtureStoreCheck evidence(void* context) {
        return static_cast<Input*>(context)->store;
    }
    static FixtureEntropyEvidence entropy(void*) {
        return {7,true,true,true,true,active,true};
    }
};
}
void esp_chip_info(esp_chip_info_t* out) { *out={CHIP_ESP32S3,0,0,2}; }
esp_err_t esp_efuse_mac_get_default(std::uint8_t* out) {
    ++mac_reads;
    std::array<unsigned char,6> mac{0x24,0x12,0x34,0x56,0x78,0x9a};
    if (mode=="board" || (mode=="after-entropy" && disables) ||
        (mode=="after-write" && mac_reads>=5)) ++mac[5];
    std::copy(mac.begin(),mac.end(),out);
    return ESP_OK;
}
void bootloader_random_enable() { assert(!active); ++enables; active=true; }
void bootloader_random_disable() { ++disables; if (mode!="cleanup") active=false; }
void esp_fill_random(void* out,std::size_t size) {
    assert(active && size==8);
    const FixtureEntropyBytes bytes=++random_reads==1?
        FixtureEntropyBytes{1,2,3,4,5,6,7,8}:FixtureEntropyBytes{8,7,6,5,4,3,2,1};
    if (mode=="rng") std::memset(out,0,size);
    else std::memcpy(out,bytes.data(),size);
}
int main(int argc,char** argv) {
    assert(argc==2);
    mode=argv[1];
    FixtureTrustBinding binding{board,{},7};
    binding.owner_key[0]=2;
    FixtureBootRecord reviewed{binding,1,prior};
    FixtureTlsTrust trust(binding);
    Input input{{{binding,board,true,true,true},true,true}};
    if (mode=="trust") ++input.store.identity.stored.generation;
    FixtureEntropySource source(Input::entropy,&input);
    Store store;
    assert(encode_fixture_boot(reviewed,store.bytes));
    FixtureBootIdentity owner(reviewed,trust,source,store,Input::evidence,&input);
    FixtureBootEpoch::BootId boot{};
    auto expected=Result::confirmed;
    if (mode=="board" || mode=="trust") expected=Result::denied;
    else if (mode=="rng") expected=Result::entropy_failed;
    else if (mode=="cleanup") expected=Result::cleanup_uncertain;
    else if (mode=="after-entropy") expected=Result::storage_denied;
    else if (mode=="write" || mode=="readback" || mode=="after-write")
        expected=Result::storage_uncertain;
    else assert(mode=="valid");
    assert(owner.establish(boot)==expected);
    if (expected==Result::confirmed) {
        assert(boot[7]==2 && boot[8]==8 && store.writes==1 && store.commits==1);
        assert(enables==1 && disables==1 && mac_reads==7);
    } else {
        assert(boot==FixtureBootEpoch::BootId{} && store.aborts && !trust.check(input.store.identity));
        if (expected==Result::denied) assert(!enables && !store.reads);
        if (expected!=Result::storage_uncertain) assert(!store.writes && !store.commits);
        else assert(store.writes==1);
    }
    const auto writes=store.writes;
    assert(owner.establish(boot)==Result::denied && boot==FixtureBootEpoch::BootId{});
    assert(store.writes==writes);
}
