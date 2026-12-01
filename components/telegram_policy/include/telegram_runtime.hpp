#pragma once
#include "bot_post_driver.hpp"
#include "delivery_nvs.hpp"
#include "telegram_profile.hpp"
#include "bot_preflight.hpp"

namespace powerwatch {
// Explicit synchronous step only. One caller and one exclusive NVS owner;
// do not run on the LCD task. No task creation or automatic activation.
class TelegramRuntime {
public:
    explicit TelegramRuntime(bool admitted) : admitted_(admitted),store_(admitted),chain_(store_) {}
    TelegramRuntime(const TelegramRuntime&)=delete;
    TelegramRuntime& operator=(const TelegramRuntime&)=delete;
    ~TelegramRuntime() {
        auto* bytes=static_cast<volatile char*>(token_.data());
        for (std::size_t i=0;i<token_.size();++i) bytes[i]=0;
    }
    // One explicit preflight attempt per runtime. No automatic retries,
    // and no delivery configuration until both read-only checks succeed.
    bool configure_profile(const TelegramProfile& profile,std::uint64_t boot,
                           bool opt_in,LiveBotGate gate,void* context,
                           const std::atomic_bool& cancel) {
        if (!admitted_ || attempted_ || !opt_in || !boot || !gate ||
            !private_target(profile.meter()) || profile.chat()>=0 ||
            !profile.bot() || bot_token_id(profile.token())!=profile.bot() ||
            cancel.load() || !gate(context)) return false;
        attempted_=true;
        const auto token=profile.token();
        auto exchange=[&](const BotRequest& request,auto verify) {
            BotPostDriver driver(token,gate,context,cancel);
            return verify(driver.post(request));
        };
        if (!bot_preflight(exchange,profile.chat(),profile.bot()) ||
            cancel.load() || !gate(context)) return false;
        const auto now=static_cast<std::uint64_t>(esp_timer_get_time()/1000);
        if (!chain_.configure(profile.meter(),boot,profile.chat(),profile.bot(),
                              true,now)) return false;
        for (std::size_t i=0;i<token.size();++i) token_[i]=token[i];
        token_size_=token.size();
        return true;
    }
    ChainResult step(BoundMeasurement sample,
                     LiveBotGate gate,void* context,const std::atomic_bool& cancel) {
        BotPostDriver driver({token_.data(),token_size_},gate,context,cancel);
        return chain_.step(driver,sample,driver.now_ms(),driver.admitted());
    }
private:
    std::array<char,128> token_{};
    std::size_t token_size_=0;
    bool admitted_=false,attempted_=false;
    DeliveryNvs store_;
    DeliveryChain<DeliveryNvs> chain_;
};
}
