#pragma once
#include "bot_post_driver.hpp"
#include "delivery_nvs.hpp"

namespace powerwatch {
// Explicit synchronous step only. One caller and one exclusive NVS owner;
// do not run on the LCD task. No task creation or automatic activation.
class TelegramRuntime {
public:
    explicit TelegramRuntime(bool admitted) : store_(admitted),chain_(store_) {}
    TelegramRuntime(const TelegramRuntime&)=delete;
    TelegramRuntime& operator=(const TelegramRuntime&)=delete;
    bool configure(const IPv4& meter,std::uint64_t boot,std::int64_t chat,
                   bool opt_in,std::uint64_t now) {
        return chain_.configure(meter,boot,chat,opt_in,now);
    }
    ChainResult step(BoundMeasurement sample,std::string_view token,
                     LiveBotGate gate,void* context,const std::atomic_bool& cancel) {
        BotPostDriver driver(token,gate,context,cancel);
        return chain_.step(driver,sample,driver.now_ms(),driver.admitted());
    }
private:
    DeliveryNvs store_;
    DeliveryChain<DeliveryNvs> chain_;
};
}
