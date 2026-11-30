#include "shelly_profile_fixture.hpp"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace powerwatch;
namespace {
unsigned opens=0,closes=0;
bool missing=false,short_read=false;
}
esp_err_t nvs_open(const char* ns,nvs_open_mode_t mode,nvs_handle_t* h) {
    assert(std::strcmp(ns,"pw_shelly")==0 && mode==NVS_READONLY);
    ++opens;
    if (missing) return ESP_FAIL;
    *h=1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* n) {
    assert(h==1 && std::strcmp(key,"profile")==0 && *n==fixture.size());
    std::memcpy(out,fixture.data(),fixture.size());
    if (short_read) --*n;
    return ESP_OK;
}
void nvs_close(nvs_handle_t h) { assert(h==1); ++closes; }
int main() {
    constexpr IPv4 target{192,168,1,10};
    ShellyProfile p;
    assert(decode_shelly_profile(fixture,p) && p.target==target);
    assert(p.auth().realm=="shellypro3em-fixture" && p.auth().password=="fixture-pass");
    for (unsigned i=0;i<fixture.size();++i) {
        auto bad=fixture; bad[i]^=1;
        assert(!decode_shelly_profile(bad,p) && !p.valid);
        assert((p.password==std::array<char,129>{}));
    }
    assert(!load_shelly_profile(false,target,p) && opens==0);
    assert(load_shelly_profile(true,target,p) && opens==closes);
    assert(!load_shelly_profile(true,{192,168,1,11},p) && !p.valid);
    short_read=true;
    assert(!load_shelly_profile(true,target,p) && opens==closes);
    short_read=false; missing=true;
    assert(!load_shelly_profile(true,target,p) && p.auth().password.empty());
    std::puts("Shelly profile/NVS: PASS (240 corruption cases, IP binding, admission)");
}
