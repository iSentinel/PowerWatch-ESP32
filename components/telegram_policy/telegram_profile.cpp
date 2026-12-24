#include "telegram_profile.hpp"
#include "nvs.h"
#include "secure_wipe.hpp"

namespace powerwatch {
namespace {
std::uint64_t get(const TelegramProfileRecord& b,unsigned offset,unsigned count) {
    std::uint64_t n=0;
    for (unsigned i=0;i<count;++i) n|=std::uint64_t{b[offset+i]}<<(i*8);
    return n;
}
}
void TelegramProfile::clear() {
    secure_wipe(token_.data(),token_.size());
    size_=0; meter_={}; chat_=0; bot_=0;
}
bool decode_telegram_profile(const TelegramProfileRecord& b,TelegramProfile& out) {
    out.clear();
    if (b[0]!='P'||b[1]!='W'||b[2]!='T'||b[3]!='G'||b[4]!=1||
        !b[5]||b[5]>128||b[6]||b[7]||
        get(b,156,4)!=delivery_crc(b.data(),156)) return false;
    const IPv4 meter{b[8],b[9],b[10],b[11]};
    const auto raw=get(b,12,8);
    constexpr auto max=static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    const auto chat=raw<=max?static_cast<std::int64_t>(raw):
        -1-static_cast<std::int64_t>(~raw);
    constexpr auto limit=static_cast<std::int64_t>(bot_id_max);
    const auto bot=get(b,20,8);
    const std::string_view token(reinterpret_cast<const char*>(b.data()+28),b[5]);
    if (!private_target(meter)||!chat||chat < -limit||chat>limit||
        !bot||bot_token_id(token)!=bot) return false;
    for (unsigned i=b[5];i<128;++i) if (b[28+i]) return false;
    out.meter_=meter; out.chat_=chat; out.bot_=bot; out.size_=token.size();
    for (std::size_t i=0;i<token.size();++i) out.token_[i]=token[i];
    return true;
}
bool load_telegram_profile(bool admitted,const IPv4& meter,TelegramProfile& out) {
    out.clear();
    if (!admitted||!private_target(meter)) return false;
    nvs_handle_t h{};
    if (nvs_open("pw_telegram",NVS_READONLY,&h)!=ESP_OK) return false;
    TelegramProfileRecord b{};
    std::size_t size=b.size();
    const bool ok=nvs_get_blob(h,"profile",b.data(),&size)==ESP_OK &&
        size==b.size() && decode_telegram_profile(b,out) && out.meter()==meter;
    nvs_close(h);
    secure_wipe(b.data(),b.size());
    if (!ok) out.clear();
    return ok;
}

bool load_telegram_admins(TelegramAdmins& out) {
    out={};
    nvs_handle_t h{};
    if (nvs_open("pw_telegram",NVS_READONLY,&h)!=ESP_OK) return false;
    TelegramAdminsRecord b{};
    std::size_t size=b.size();
    const bool ok=nvs_get_blob(h,"admins",b.data(),&size)==ESP_OK &&
        size==b.size() && decode_telegram_admins(b,out);
    nvs_close(h);
    return ok;
}
}
