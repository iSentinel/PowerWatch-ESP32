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
enum class ChainResult { idle, acknowledged, delivered, cooldown, locked };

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
        meter_=meter; boot_=boot; chat_=chat;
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

    template<class Driver>
    ChainResult step(Driver& driver,BoundMeasurement sample,
                     std::uint64_t now,bool admitted,MeterNotice notice=MeterNotice::none) {
        if (locked_ || owner_.locked()) return ChainResult::locked;
        if (!configured_) return ChainResult::idle;
        if (now<last_) return lock();
        last_=now;
        if (admitted && sample.target==meter_ && !sample.snapshot.locked &&
            !observe_gap(sample.snapshot,now)) return lock();
        const auto projection=voltage_projection(meter_,sample,now,admitted,true);
        if (!projection.context.admitted) {
            if (!admitted || sample.target!=meter_ || sample.snapshot.locked ||
                fresh_measurement(sample.snapshot,now,true).observation.received)
                return ChainResult::idle;
            return diagnostic(driver,notice,now);
        }
        if (projection.size && projection.context.event_sequence==sent_sequence_ &&
            projection.view()==std::string_view(sent_.data(),sent_size_))
            return ChainResult::idle;
        const auto plan=gap_.admitted
            ? owner_.prepare_rebaseline(gap_,projection.context,boot_,chat_,now)
            : owner_.prepare(projection.context,boot_,chat_,now);
        switch (plan.action) {
        case DeliveryAction::none: return ChainResult::idle;
        case DeliveryAction::persist_ack: return ChainResult::acknowledged;
        case DeliveryAction::reconcile: return lock();
        case DeliveryAction::persist_then_send: {
            const auto result=transmit(driver,plan.next,projection);
            if (result==ChainResult::delivered) gap_={};
            return result;
        }
        }
        return lock();
    }

private:
    ChainResult lock() { locked_=true; return ChainResult::locked; }

    bool observe_gap(const MeasurementSnapshot& s,std::uint64_t now) {
        const auto& e=s.last_event;
        if (s.state!=MainsState::unknown || !e.sequence ||
            e.event.change!=SupplyChange::unknown ||
            e.event.current!=MainsState::unknown || !e.event.continuity_lost ||
            now<s.published_ms || now-s.published_ms>4000 ||
            e.event.observed_ms>s.published_ms) return true;
        MessageContext observed{};
        observed.admitted=true;
        observed.event_sequence=e.sequence;
        observed.event=e.event;
        if (gap_.admitted && !same_observed_event(gap_,observed)) return false;
        gap_=observed;
        return true;
    }

    template<class Driver>
    ChainResult diagnostic(Driver& driver,MeterNotice notice,std::uint64_t now) {
        const auto projection=meter_notice_projection(notice);
        if (!projection.size || (sent_sequence_==0 &&
            projection.view()==std::string_view(sent_.data(),sent_size_)))
            return ChainResult::idle;
        const auto plan=owner_.prepare_diagnostic(boot_,chat_,now);
        if (plan.action==DeliveryAction::reconcile) return lock();
        if (plan.action!=DeliveryAction::persist_then_send) return ChainResult::idle;
        return transmit(driver,plan.next,projection);
    }

    template<class Driver>
    ChainResult transmit(Driver& driver,const DeliveryState& pending,
                         const VoltageProjection& projection) {
        BotRequest request{};
        if (!make_bot_request(pending,projection.view(),request)) return lock();
        const auto response=driver.post(request);
        const auto now=driver.now_ms();
        if (now<last_) return lock();
        last_=now;
        const auto reply=decode_bot_reply(response.body,response.status,
                                          response.authenticated_complete,pending);
        if (!owner_.accept(pending.attempt,reply,now)) return lock();
        if (owner_.locked()) return lock();
        if (reply.outcome==RetryResult::rate_limited) return ChainResult::cooldown;
        sent_=projection.text;
        sent_size_=projection.size;
        sent_sequence_=projection.context.event_sequence;
        return ChainResult::delivered;
    }

    DeliveryOwner<Store> owner_;
    IPv4 meter_{};
    std::uint64_t boot_=0,last_=0,sent_sequence_=0;
    std::int64_t chat_=0;
    MessageContext gap_{};
    std::array<char,160> sent_{};
    std::size_t sent_size_=0;
    bool configured_=false,locked_=false;
};
}
