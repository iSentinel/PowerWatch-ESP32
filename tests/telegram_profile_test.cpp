#include "telegram_profile_fixture.hpp"
#include "nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace powerwatch;
namespace {
unsigned opens=0,closes=0;
bool missing=false,short_read=false;
// Admin record for user 77, same bytes as encode_admins([77]) in Python.
TelegramAdminsRecord admins_fixture() {
    TelegramAdminsRecord b{'P','W','T','A',1,1,0,0,77};
    const auto crc=delivery_crc(b.data(),40);
    for (unsigned i=0;i<4;++i) b[40+i]=static_cast<std::uint8_t>(crc>>(8*i));
    return b;
}
}
esp_err_t nvs_open(const char* ns,nvs_open_mode_t mode,nvs_handle_t* h) {
    assert(std::strcmp(ns,"pw_telegram")==0 && mode==NVS_READONLY);
    ++opens;
    if (missing) return ESP_FAIL;
    *h=1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* n) {
    if (std::strcmp(key,"admins")==0) {
        const auto b=admins_fixture();
        assert(h==1 && *n==b.size());
        std::memcpy(out,b.data(),b.size());
        if (short_read) --*n;
        return ESP_OK;
    }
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
    TelegramAdmins admins;
    assert(!load_telegram_admins(admins) && !admins.count);
    short_read=false;
    assert(load_telegram_admins(admins) && admins.allows(77) && opens==closes);
    missing=true;
    assert(!load_telegram_profile(true,meter,p) && !p.chat());
    assert(!load_telegram_admins(admins) && !admins.count);
    std::puts("Telegram profile/NVS: PASS (160 corruption cases, IP binding, admission, admins)");
}
