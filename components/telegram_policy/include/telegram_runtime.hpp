#pragma once
#include "bot_post_driver.hpp"
#include "delivery_nvs.hpp"
#include "telegram_profile.hpp"

namespace powerwatch {
// Explicit synchronous step only. One caller and one exclusive NVS owner;
// do not run on the LCD task. No task creation or automatic activation.
class TelegramRuntime {
public:
    explicit TelegramRuntime(bool admitted) : store_(admitted),chain_(store_) {}
    TelegramRuntime(const TelegramRuntime&)=delete;
    TelegramRuntime& operator=(const TelegramRuntime&)=delete;
    ~TelegramRuntime() {
        auto* bytes=static_cast<volatile char*>(token_.data());
        for (std::size_t i=0;i<token_.size();++i) bytes[i]=0;
    }
    bool configure(const IPv4& meter,std::uint64_t boot,std::int64_t chat,
                   std::string_view token,bool opt_in,std::uint64_t now) {
        const auto bot=bot_token_id(token);
        if (!bot || !chain_.configure(meter,boot,chat,bot,opt_in,now)) return false;
        for (std::size_t i=0;i<token.size();++i) token_[i]=token[i];
        token_size_=token.size();
        return true;
    }
    bool configure_profile(const TelegramProfile& profile,std::uint64_t boot,
                           bool opt_in,std::uint64_t now) {
        return configure(profile.meter(),boot,profile.chat(),profile.token(),opt_in,now);
    }
    ChainResult step(BoundMeasurement sample,
                     LiveBotGate gate,void* context,const std::atomic_bool& cancel) {
        BotPostDriver driver({token_.data(),token_size_},gate,context,cancel);
        return chain_.step(driver,sample,driver.now_ms(),driver.admitted());
    }
private:
    std::array<char,128> token_{};
    std::size_t token_size_=0;
    DeliveryNvs store_;
    DeliveryChain<DeliveryNvs> chain_;
};
}
