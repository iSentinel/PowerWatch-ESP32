#include "local_hybrid.hpp"
#include "shelly_profile_fixture.hpp"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace powerwatch;
// No real NVS access in this host fixture.
esp_err_t nvs_open(const char*,nvs_open_mode_t,nvs_handle_t*) { return ESP_FAIL; }
esp_err_t nvs_get_blob(nvs_handle_t,const char*,void*,std::size_t*) { return ESP_FAIL; }
void nvs_close(nvs_handle_t) {}
struct Driver {
    bool network=false, credentials=true, pair=true, meter=true;
    unsigned reads=0,pairs=0,meters=0;
    bool ready(const IPv4&,const IPv4&) { return network; }
    bool load(const IPv4&,ShellyProfile& p) {
        ++reads;
        return credentials && decode_shelly_profile(fixture,p);
    }
    bool start_pair(const IPv4&,const IPv4&) { ++pairs; return pair; }
    bool start_meter(const IPv4&,ShellyAuth auth) {
        ++meters;
        assert(auth.required && auth.password=="fixture-pass");
        return meter;
    }
};

int main() {
    using S=LocalHybridState;
    HybridProfile p{};
    p.enabled=true;
    p.meter={192,168,1,10}; p.reference={192,168,1,1};
    std::memcpy(p.uuid.data(),"01234567-89ab-cdef-0123-456789abcdef",36);
    Driver d;
    LocalHybrid runtime;
    assert(!runtime.configure(p,false));
    assert(runtime.step(d)==S::disabled && !d.reads);
    assert(runtime.configure(p,true));
    assert(!runtime.configure(p,true));
    assert(runtime.step(d)==S::waiting && !d.reads);
    assert(!runtime.config().enabled);
    d.network=true;
    assert(runtime.step(d)==S::running && d.reads==1 && d.pairs==1 && d.meters==1);
    assert(runtime.config().enabled);
    assert(runtime.step(d)==S::running && d.reads==1 && d.pairs==1);
    for (unsigned fault=0;fault<3;++fault) {
        LocalHybrid failed;
        Driver f;
        f.network=true; f.credentials=fault!=0; f.pair=fault!=1; f.meter=fault!=2;
        assert(failed.configure(p,true));
        assert(failed.step(f)==S::locked && !failed.config().enabled);
        assert(failed.step(f)==S::locked && f.reads==1);
        assert(f.pairs==(fault?1:0) && f.meters==(fault==2?1:0));
    }
    std::puts("Local hybrid lifecycle: PASS (denied, wait, once, partial failure)");
}
