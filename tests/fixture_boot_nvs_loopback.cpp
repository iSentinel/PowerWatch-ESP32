#include "fixture_boot_nvs_loopback.hpp"
#include "fixture_boot_nvs.hpp"
#include <cassert>
#include <cstring>

using namespace powerwatch::management;
namespace {
FixtureBootBytes disk{},staged{};
std::string_view fault;
bool opened=false;
nvs_open_mode_t mode=NVS_READONLY;
unsigned reads=0,writes=0,commits=0;
}
esp_err_t nvs_open(const char* name,nvs_open_mode_t m,nvs_handle_t* h) {
    assert(!opened && std::strcmp(name,"pw_tls_qa")==0);
    opened=true; mode=m; *h=1;
    return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* size) {
    assert(opened && h==1 && std::strcmp(key,"boot_v1")==0);
    assert(out && *size==disk.size());
    ++reads;
    if (reads==3 && fault=="boot-readback") return ESP_FAIL;
    std::memcpy(out,disk.data(),disk.size());
    return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h,const char* key,const void* in,std::size_t size) {
    assert(opened && h==1 && mode==NVS_READWRITE && std::strcmp(key,"boot_v1")==0);
    assert(size==staged.size());
    ++writes; std::memcpy(staged.data(),in,size);
    return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t h) {
    assert(opened && h==1 && mode==NVS_READWRITE);
    ++commits;
    disk=staged; // Even an error may have persisted the update.
    return fault=="boot-commit"?ESP_FAIL:ESP_OK;
}
void nvs_close(nvs_handle_t h) { assert(opened && h==1); opened=false; }

namespace powerwatch::management::test {
FixtureStoreResult advance_boot(const FixtureTrustBinding& binding,FixtureTlsTrust& trust,
    const FixtureTrustObservation& identity,std::string_view scenario,FixtureBootEpoch::BootId& boot) {
    assert(!opened && !reads && !writes && !commits);
    fault=scenario;
    FixtureBootRecord initial{binding,1,{0x34,0x34,0x34,0x34,0x34,0x34,0x34,0x34}};
    assert(encode_fixture_boot(initial,disk));
    FixtureStoreCheck evidence{identity,true,true};
    auto check=[](void* context){return *static_cast<FixtureStoreCheck*>(context);};
    FixtureBootNvs store(true);
    FixtureBootTransaction tx(initial,trust,store,check,&evidence);
    const auto result=tx.advance({0x78,0x78,0x78,0x78,0x78,0x78,0x78,0x78},true,boot);
    assert(!opened && writes==1 && commits==1);
    if (scenario=="boot-commit" || scenario=="boot-readback") {
        assert(result==FixtureStoreResult::uncertain && boot==FixtureBootEpoch::BootId{});
        assert(!trust.check(identity));
    } else {
        assert(result==FixtureStoreResult::confirmed && reads==3);
        assert(boot[7]==2 && boot[8]==0x78);
    }
    return result;
}
}
