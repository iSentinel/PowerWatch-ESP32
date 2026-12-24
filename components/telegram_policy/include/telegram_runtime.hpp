#pragma once
#include "bot_post_driver.hpp"
#include "delivery_nvs.hpp"
#include "telegram_profile.hpp"
#include "bot_preflight.hpp"
#include "bot_commands.hpp"
#include "channel_state.hpp"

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
    // One step: the startup check first, then the channel message.
    ChainResult step(const VoltageProjection& projection,
                     LiveBotGate gate,void* context,const std::atomic_bool& cancel) {
        if (failed_) return ChainResult::locked;
        if (!prepared_) return ChainResult::idle;
        const std::string_view token{token_.data(),token_size_};
        BotPostDriver driver(token,gate,context,cancel);
        if (verified_) {
            const auto result=chain_.step(driver,projection,driver.now_ms());
            cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
            return result;
        }
        if (driver.now_ms()<startup_due_ || !chain_.preflight_ready(driver.now_ms()))
            return chain_.locked()?ChainResult::locked:ChainResult::cooldown;
        if (!driver.admitted()) return ChainResult::idle;
        return check_startup(gate,context,cancel);
    }
    // Answer at most one admin command. Runs only after the startup check
    // passed. A failed poll or reply is skipped and never stops channel posts.
    void poll_commands(const VoltageProjection& projection,LiveBotGate gate,void* context,
                       const std::atomic_bool& cancel,const TelegramAdmins& admins) {
        if (!verified_ || failed_ || !admins.count) return;
        BotPostDriver driver({token_.data(),token_size_},gate,context,cancel);
        notify_admins(driver,admins);
        BotUpdate update{};
        if (!fetch_update(gate,context,cancel,update)) return;
        const auto kind=classify_command(update,admins);
        if (kind==BotCommandKind::ignore) return;
        send_private(driver,update.chat,answer(kind,projection,driver.now_ms()));
    }
    // True while a new channel message waits for the admin's /sent or /resend.
    bool waiting_for_admin() const { return chain_.waiting_for_admin(); }
private:
    std::string_view answer(BotCommandKind kind,const VoltageProjection& projection,
                            std::uint64_t now) {
        if (kind==BotCommandKind::status) return status_text(projection);
        if (kind==BotCommandKind::help) return help_text();
        const bool done=chain_.resolve_create(kind==BotCommandKind::sent,now);
        if (done) notified_=false;
        return resolve_answer_text(done);
    }
    // Ask the admins once per unknown create. In a private chat the chat
    // ID is the user ID. A failed notice is not repeated; /status still works.
    void notify_admins(BotPostDriver& driver,const TelegramAdmins& admins) {
        if (notified_ || !chain_.waiting_for_admin()) return;
        notified_=true;
        for (std::size_t i=0;i<admins.count;++i)
            send_private(driver,admins.ids[i],unknown_create_text());
    }
    void send_private(BotPostDriver& driver,std::int64_t chat,std::string_view text) {
        BotRequest reply{};
        if (make_private_reply(chat,text,reply)) driver.post(reply);
        cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
    }
    // Ask Telegram for the next message when the poll interval has passed.
    bool fetch_update(LiveBotGate gate,void* context,const std::atomic_bool& cancel,
                      BotUpdate& update) {
        BotPostDriver driver({token_.data(),token_size_},gate,context,cancel);
        const auto now=driver.now_ms();
        BotRequest request{};
        if (!poller_.due(now) || !poller_.request(now,request)) return false;
        const bool got=poller_.accept(driver.post(request),update);
        cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
        return got;
    }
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
        const bool passed=bot_preflight(exchange,chat_,bot_);
        if (cancel.load()) { failed_=true; return ChainResult::locked; }
        if (!passed || !gate(context)) return startup_failed(retry);
        verified_=true;
        return ChainResult::idle; // Delivery begins only on the next step.
    }
    // The startup check failed: wait and try again. A "too many requests"
    // pause is stored in NVS; any other failure waits 1, 5, then 30 minutes.
    ChainResult startup_failed(std::uint64_t retry_seconds) {
        const auto now=static_cast<std::uint64_t>(esp_timer_get_time()/1000);
        if (retry_seconds) {
            if (chain_.preflight_rate_limit(retry_seconds,now)) return ChainResult::cooldown;
            failed_=true;
            return ChainResult::locked;
        }
        if (startup_failures_<3) ++startup_failures_;
        startup_due_=now+std::uint64_t{failure_pause(startup_failures_)}*1000;
        return ChainResult::cooldown;
    }
    std::uint64_t startup_due_=0;
    std::uint8_t startup_failures_=0;
    std::array<char,128> token_{};
    std::size_t token_size_=0;
    std::int64_t chat_=0;
    std::uint64_t bot_=0;
    CommandPoller poller_{};
    bool cleanup_ok_=true;
    bool notified_=false;  // admins were asked about the unknown create
    bool admitted_=false,attempted_=false,prepared_=false,verified_=false,failed_=false;
    DeliveryNvs store_;
    DeliveryChain<DeliveryNvs> chain_;
};
}
