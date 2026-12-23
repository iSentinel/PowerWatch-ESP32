#pragma once
#include "delivery_record.hpp"
#include "telegram_admins.hpp"
#include "icmp_packet.hpp"

namespace powerwatch {
using TelegramProfileRecord=std::array<std::uint8_t,160>;
class TelegramProfile {
public:
    TelegramProfile()=default;
    TelegramProfile(const TelegramProfile&)=delete;
    TelegramProfile& operator=(const TelegramProfile&)=delete;
    ~TelegramProfile() { clear(); }
    void clear();
    IPv4 meter() const { return meter_; }
    std::int64_t chat() const { return chat_; }
    std::uint64_t bot() const { return bot_; }
    std::string_view token() const { return {token_.data(),size_}; }
private:
    friend bool decode_telegram_profile(const TelegramProfileRecord&,TelegramProfile&);
    IPv4 meter_{};
    std::int64_t chat_=0;
    std::uint64_t bot_=0;
    std::array<char,128> token_{};
    std::size_t size_=0;
};
bool decode_telegram_profile(const TelegramProfileRecord& record,TelegramProfile& out);
bool load_telegram_profile(bool admitted,const IPv4& meter,TelegramProfile& out);
// Reads "pw_telegram/admins". False (and no admins) if missing or damaged:
// then the bot answers nobody, but channel posts still work.
bool load_telegram_admins(TelegramAdmins& out);
}
