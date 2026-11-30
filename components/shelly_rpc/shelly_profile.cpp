#include "shelly_profile.hpp"
#include "shelly_digest.hpp"
#include "nvs.h"
#include <cstring>

namespace powerwatch {
namespace {
std::uint32_t crc(const ShellyRecord& b) {
    std::uint32_t value=0xffffffffU;
    for (unsigned i=0;i<236;++i) {
        value^=b[i];
        for (unsigned bit=0;bit<8;++bit)
            value=(value>>1)^(0xedb88320U & (0U-(value&1U)));
    }
    return ~value;
}
bool realm_char(unsigned char c) {
    return (c>='A'&&c<='Z') || (c>='a'&&c<='z') ||
           (c>='0'&&c<='9') || c=='-' || c=='_' ||
           c=='+' || c=='/' || c=='=' || c=='.';
}
bool fields(const ShellyRecord& b) {
    for (unsigned i=0;i<96;++i)
        if (i<b[5] ? !realm_char(b[12+i]) : b[12+i]!=0) return false;
    for (unsigned i=0;i<128;++i)
        if (i<b[6] ? b[108+i]<32 || b[108+i]>126 : b[108+i]!=0) return false;
    return true;
}
}

void ShellyProfile::clear() {
    wipe_digest(password.data(),password.size());
    wipe_digest(realm.data(),realm.size());
    target={};
    valid=false;
}

bool decode_shelly_profile(const ShellyRecord& b,ShellyProfile& out) {
    out.clear();
    if (b[0]!='P'||b[1]!='W'||b[2]!='S'||b[3]!='H'||b[4]!=1||b[7]||
        !b[5]||b[5]>96||!b[6]||b[6]>128) return false;
    std::uint32_t stored=0;
    for (unsigned i=0;i<4;++i) stored|=std::uint32_t{b[236+i]}<<(8*i);
    const IPv4 ip{b[8],b[9],b[10],b[11]};
    if (stored!=crc(b)||!private_target(ip)||!fields(b)) return false;
    out.target=ip;
    std::memcpy(out.realm.data(),b.data()+12,b[5]);
    std::memcpy(out.password.data(),b.data()+108,b[6]);
    out.valid=true;
    return true;
}

bool load_shelly_profile(bool admitted,const IPv4& target,ShellyProfile& out) {
    out.clear();
    if (!admitted || !private_target(target)) return false;
    nvs_handle_t handle{};
    if (nvs_open("pw_shelly",NVS_READONLY,&handle)!=ESP_OK) return false;
    ShellyRecord b{};
    std::size_t size=b.size();
    const bool ok=nvs_get_blob(handle,"profile",b.data(),&size)==ESP_OK &&
                  size==b.size() && decode_shelly_profile(b,out) && out.target==target;
    nvs_close(handle);
    wipe_digest(b.data(),b.size());
    if (!ok) out.clear();
    return ok;
}
}
