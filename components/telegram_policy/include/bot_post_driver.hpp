#pragma once
#include "bot_post.hpp"
#include "delivery_chain.hpp"
#include "esp_timer.h"
#include <memory>
#include <new>

namespace powerwatch {
// A driver is constructed for one synchronous step. No copy or replay.
// Token is borrowed; caller owns its lifetime and identity qualification.
using LiveBotGate = bool (*)(void*);
class BotPostDriver {
public:
    BotPostDriver(std::string_view token,LiveBotGate gate,void* context,
                  const std::atomic_bool& cancel)
        : token_(token),gate_(gate),context_(context),cancel_(cancel) {}
    BotPostDriver(const BotPostDriver&)=delete;
    BotPostDriver& operator=(const BotPostDriver&)=delete;
    ~BotPostDriver() { clear(); }

    bool admitted() const { return gate_ && !cancel_.load() && gate_(context_); }
    std::uint64_t now_ms() const {
        return static_cast<std::uint64_t>(esp_timer_get_time()/1000);
    }

    bool cleanup_ok() const { return cleanup_ok_; }

    BotResponseView post(const BotRequest& request) { return exchange(request,bot_post); }
    BotResponseView post(const BotUpload& upload) { return exchange(upload,bot_upload); }

private:
    template<class Request,class Send>
    BotResponseView exchange(const Request& request,Send send) {
        if (used_) { clear(); return {}; }
        used_=true;
        if (!admitted()) return {};
        body_.reset(new (std::nothrow) char[bot_body_limit]{});
        if (!body_ || !admitted()) { clear(); return {}; }
        const auto result=send(request,token_,body_.get(),bot_body_limit,
                               true,true,cancel_);
        cleanup_ok_=result.cleanup_ok;
        if (!result.authenticated_complete || !admitted()) {
            clear();
            return {};
        }
        return {{body_.get(),result.size},result.status,true};
    }

    void clear() {
        if (!body_) return;
        auto* bytes=static_cast<volatile char*>(body_.get());
        for (std::size_t i=0;i<bot_body_limit;++i) bytes[i]=0;
        body_.reset();
    }
    std::string_view token_;
    LiveBotGate gate_;
    void* context_;
    const std::atomic_bool& cancel_;
    std::unique_ptr<char[]> body_{};
    bool used_=false,cleanup_ok_=true;
};
}
