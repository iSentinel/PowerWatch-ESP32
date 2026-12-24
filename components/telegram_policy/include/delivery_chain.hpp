#pragma once
#include "delivery_owner.hpp"
#include "bot_request.hpp"
#include "voltage_text.hpp"

namespace powerwatch {
struct BotResponseView {
    std::string_view body{};
    int status=0;
    bool authenticated_complete=false;
};
// waiting: a new message may or may not be in the channel; nothing is
// sent until the admin answers (resolve_create).
enum class ChainResult { idle, delivered, cooldown, waiting, locked };

// One synchronous caller, one exclusive Store and one transport owner.
// Driver must recheck admission immediately before POST, never retry,
// and retain the response view until the next call.
template<class Store>
class DeliveryChain {
public:
    explicit DeliveryChain(Store& store) : owner_(store) {}
    DeliveryChain(const DeliveryChain&)=delete;
    DeliveryChain& operator=(const DeliveryChain&)=delete;

    bool configure(const IPv4& meter,std::uint64_t boot,std::int64_t chat,
                   std::uint64_t bot,bool opt_in,std::uint64_t now) {
        constexpr std::int64_t limit=4503599627370495LL;
        if (configured_ || locked_ || !opt_in || !private_target(meter) ||
            !boot || !bot || bot>bot_id_max || !chat || chat < -limit || chat>limit) return false;
        if (!owner_.load(now) || !owner_.scope_matches(boot,chat,bot)) { locked_=true; return false; }
        boot_=boot; chat_=chat;
        configured_=true;
        last_=now;
        return true;
    }

    bool preflight_ready(std::uint64_t now) {
        return configured_ && !locked_ && owner_.preflight_ready(now);
    }
    bool preflight_rate_limit(std::uint64_t seconds,std::uint64_t now) {
        return configured_ && !locked_ && owner_.preflight_rate_limit(seconds,now);
    }
    bool locked() const { return locked_ || owner_.locked(); }
    bool waiting_for_admin() const { return configured_ && owner_.waiting_for_admin(); }
    bool create_code(CreateCode& out) const { return configured_ && owner_.create_code(out); }
    bool resolve_create(bool posted,std::string_view code,std::uint64_t now) {
        if (!configured_ || locked_ || now<last_) return false;
        last_=now;
        if (owner_.resolve_create(posted,code,now)) return true;
        locked_=owner_.locked();
        return false;
    }

    // projection: the message for the current channel state (see
    // channel_projection). Without text nothing is sent this step.
    template<class Driver>
    ChainResult step(Driver& driver,const VoltageProjection& projection,std::uint64_t now) {
        if (locked_ || owner_.locked()) return ChainResult::locked;
        if (!configured_) return ChainResult::idle;
        if (now<last_) return lock();
        last_=now;
        if (owner_.waiting_for_admin()) return ChainResult::waiting;
        if (!projection.context.admitted || !projection.size) return ChainResult::idle;
        if (projection.context.event_sequence==sent_sequence_ &&
            projection.view()==std::string_view(sent_.data(),sent_size_))
            return ChainResult::idle;
        const auto plan=owner_.prepare(projection.context,boot_,chat_,now);
        switch (plan.action) {
        case DeliveryAction::none: return ChainResult::idle;
        case DeliveryAction::reconcile: return lock();
        case DeliveryAction::persist_then_send:
            return transmit(driver,plan.next,projection);
        }
        return lock();
    }

private:
    ChainResult lock() { locked_=true; return ChainResult::locked; }

    template<class Driver>
    ChainResult transmit(Driver& driver,const DeliveryState& pending,
                         const VoltageProjection& projection) {
        BotRequest request{};
        if (!make_bot_request(pending,projection.view(),request,projection.silent)) return lock();
        const auto response=driver.post(request);
        const auto now=driver.now_ms();
        if (now<last_) return lock();
        last_=now;
        const auto reply=decode_bot_reply(response.body,response.status,
                                          response.authenticated_complete,pending);
        if (!owner_.accept(pending.attempt,reply,now)) return lock();
        if (owner_.locked()) return lock();
        if (owner_.waiting_for_admin()) return ChainResult::waiting;
        if (reply.outcome!=RetryResult::accepted && reply.outcome!=RetryResult::unchanged)
            return ChainResult::cooldown;  // not sent; tried again after the pause
        sent_=projection.text;
        sent_size_=projection.size;
        sent_sequence_=projection.context.event_sequence;
        return ChainResult::delivered;
    }

    DeliveryOwner<Store> owner_;
    std::uint64_t boot_=0,last_=0,sent_sequence_=0;
    std::int64_t chat_=0;
    decltype(VoltageProjection::text) sent_{};
    std::size_t sent_size_=0;
    bool configured_=false,locked_=false;
};
}
