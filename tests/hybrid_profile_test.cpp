#include "hybrid_nvs.hpp"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace powerwatch;
namespace {
HybridRecord stored{};
unsigned opens=0,closes=0;
bool missing=false,short_read=false;
}
esp_err_t nvs_open(const char* ns,nvs_open_mode_t mode,nvs_handle_t* h) {
    assert(std::strcmp(ns,"pw_hybrid")==0 && mode==NVS_READONLY);
    ++opens;
    if (missing) return ESP_FAIL;
    *h=1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* n) {
    assert(h==1 && std::strcmp(key,"profile")==0 && *n==stored.size());
    std::memcpy(out,stored.data(),stored.size());
    if (short_read) --*n;
    return ESP_OK;
}
void nvs_close(nvs_handle_t h) { assert(h==1); ++closes; }

int main() {
    HybridProfile p{},decoded{};
    assert(encode_hybrid(p,stored) && decode_hybrid(stored,decoded));
    assert(!decoded.enabled);
    p.enabled=p.direct_mains=p.independent_reference=true;
    p.meter={192,168,1,10}; p.reference={192,168,1,1};
    constexpr char fixture[]="01234567-89ab-cdef-0123-456789abcdef";
    std::memcpy(p.uuid.data(),fixture,p.uuid.size());
    assert(encode_hybrid(p,stored) && decode_hybrid(stored,decoded));
    assert(decoded.config().power_check_uuid==fixture && decoded.meter==p.meter);
    const HybridRecord python_fixture{80,87,72,67,1,7,0,0,192,168,1,10,192,168,1,1,48,49,50,51,52,53,54,55,45,56,57,97,98,45,99,100,101,102,45,48,49,50,51,45,52,53,54,55,56,57,97,98,99,100,101,102,15,227,26,26};
    assert(stored==python_fixture);
    for(unsigned i=0;i<stored.size();++i) {
        auto bad=stored; bad[i]^=1;
        assert(!decode_hybrid(bad,decoded) && !decoded.enabled);
    }
    assert(!load_hybrid_profile(false,decoded) && opens==0);
    assert(load_hybrid_profile(true,decoded) && decoded.enabled && opens==closes);
    short_read=true;
    assert(!load_hybrid_profile(true,decoded) && !decoded.enabled && opens==closes);
    short_read=false; missing=true;
    assert(!load_hybrid_profile(true,decoded) && !decoded.enabled);
    p.reference=p.meter;
    HybridRecord other{};
    assert(!encode_hybrid(p,other));
    p.reference={192,168,1,1}; p.uuid[0]='!';
    assert(!encode_hybrid(p,other));
    p.enabled=false;
    assert(!encode_hybrid(p,other));
    std::puts("Hybrid profile/NVS: PASS (56 corruption cases, disabled, read-only, failure)");
}
