#include "telegram_profile_fixture.hpp"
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
    assert(std::strcmp(ns,"pw_telegram")==0 && mode==NVS_READONLY);
    ++opens;
    if (missing) return ESP_FAIL;
    *h=1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* n) {
    assert(h==1 && std::strcmp(key,"profile")==0 && *n==telegram_fixture.size());
    std::memcpy(out,telegram_fixture.data(),telegram_fixture.size());
    if (short_read) --*n;
    return ESP_OK;
}
void nvs_close(nvs_handle_t h) { assert(h==1); ++closes; }
int main() {
    constexpr IPv4 meter{192,168,1,10};
    TelegramProfile p;
    assert(decode_telegram_profile(telegram_fixture,p));
    assert(p.meter()==meter && p.chat()==-123 && p.bot()==1 && p.token()=="1:fixture");
    for (unsigned i=0;i<telegram_fixture.size();++i) {
        auto bad=telegram_fixture; bad[i]^=1;
        assert(!decode_telegram_profile(bad,p) && !p.bot() && p.token().empty());
    }
    assert(!load_telegram_profile(false,meter,p) && !opens);
    assert(load_telegram_profile(true,meter,p) && opens==closes);
    assert(!load_telegram_profile(true,{192,168,1,11},p) && p.token().empty());
    short_read=true;
    assert(!load_telegram_profile(true,meter,p) && opens==closes);
    short_read=false; missing=true;
    assert(!load_telegram_profile(true,meter,p) && !p.chat());
    std::puts("Telegram profile/NVS: PASS (160 corruption cases, IP binding, admission)");
}
