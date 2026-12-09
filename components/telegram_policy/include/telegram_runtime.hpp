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
    // Load the exact durable scope before any network request. This
    // prepares the runtime; no delivery until ordered preflight succeeds.
    bool prepare_profile(const TelegramProfile& profile,std::uint64_t boot,
                         bool opt_in,std::uint64_t now) {
        if (!admitted_ || attempted_ || !opt_in || !boot ||
            !private_target(profile.meter()) || profile.chat()>=0 ||
            !profile.bot() || bot_token_id(profile.token())!=profile.bot()) return false;
        attempted_=true;
        if (!chain_.configure(profile.meter(),boot,profile.chat(),profile.bot(),
                              true,now)) return false;
        const auto token=profile.token();
        for (std::size_t i=0;i<token.size();++i) token_[i]=token[i];
        token_size_=token.size();
        bot_=profile.bot(); chat_=profile.chat(); prepared_=true;
        return true;
    }
    bool transport_cleanup_ok() const { return cleanup_ok_; }
    ChainResult step(BoundMeasurement sample,
                     LiveBotGate gate,void* context,const std::atomic_bool& cancel,
                     MeterNotice notice=MeterNotice::none) {
        if (failed_) return ChainResult::locked;
        if (!prepared_) return ChainResult::idle;
        const std::string_view token{token_.data(),token_size_};
        BotPostDriver driver(token,gate,context,cancel);
        if (verified_) {
            const auto result=chain_.step(driver,sample,driver.now_ms(),driver.admitted(),notice);
            cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
            return result;
        }
        if (!chain_.preflight_ready(driver.now_ms()))
            return chain_.locked()?ChainResult::locked:ChainResult::cooldown;
        if (!driver.admitted()) return ChainResult::idle;
        return check_startup(gate,context,cancel);
    }
private:
    ChainResult check_startup(LiveBotGate gate,void* context,
                              const std::atomic_bool& cancel) {
        std::uint64_t retry=0;
        auto exchange=[&](const BotRequest& request,auto verify) {
            BotPostDriver driver({token_.data(),token_size_},gate,context,cancel);
            const auto r=driver.post(request);
            cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
            retry=preflight_retry_after(r.body,r.status,r.authenticated_complete);
            return verify(r);
        };
        if (!bot_preflight(exchange,chat_,bot_) || cancel.load() || !gate(context)) {
            failed_=true;
            if (retry) chain_.preflight_rate_limit(
                retry,static_cast<std::uint64_t>(esp_timer_get_time()/1000));
            return ChainResult::locked;
        }
        verified_=true;
        return ChainResult::idle; // Delivery begins only on the next step.
    }
    std::array<char,128> token_{};
    std::size_t token_size_=0;
    std::int64_t chat_=0;
    std::uint64_t bot_=0;
    bool cleanup_ok_=true;
    bool admitted_=false,attempted_=false,prepared_=false,verified_=false,failed_=false;
    DeliveryNvs store_;
    DeliveryChain<DeliveryNvs> chain_;
};
}
