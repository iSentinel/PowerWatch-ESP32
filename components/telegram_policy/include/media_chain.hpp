#pragma once
#include "delivery_chain.hpp"
#include "media_request.hpp"

namespace powerwatch {
// The producer must own stable input during copying. History provenance
// is not authenticated by this metadata.
struct BoundReport {
    IPv4 meter{};
    std::uint64_t boot=0,event=0,latest_ms=0;
    graphics::VoltageReport report{};
};
struct ReportSnapshot {
    std::array<graphics::VoltageSample,graphics::report_max_samples> samples{};
    std::array<std::uint32_t,graphics::report_max_samples> times{};
    std::size_t count=0;
    std::uint32_t gap=0;
    graphics::VoltageReport view() const {
        return {samples.data(),count,times.data(),gap};
    }
    bool same(const ReportSnapshot& b) const {
        return count==b.count && gap==b.gap && samples==b.samples && times==b.times;
    }
};
inline bool capture_report(const BoundReport& input,const BoundMeasurement& sample,
    std::uint64_t boot,ReportSnapshot& out) {
    out={};
    const auto& r=input.report;
    const auto& o=sample.snapshot.observation;
    if (input.meter!=sample.target || input.boot!=boot ||
        input.event!=sample.snapshot.last_event.sequence ||
        input.latest_ms!=o.observed_ms || !r.elapsed_s ||
        !graphics::valid_voltage_report(r) ||
        std::uint64_t{r.elapsed_s[r.count-1]}*1000>input.latest_ms) return false;
    for (unsigned i=0;i<3;++i) {
        const auto p=o.phases[i];
        if (!p.valid || !std::isfinite(p.volts) || p.volts<0 || p.volts>400 ||
            r.samples[r.count-1][i]!=std::lround(p.volts*10)) return false;
    }
    out.count=r.count; out.gap=r.max_gap_s;
    for (std::size_t i=0;i<r.count;++i) {
        out.samples[i]=r.samples[i]; out.times[i]=r.elapsed_s[i];
    }
    return true;
}

// Independent mock-qualified path. Caller owns storage and transport,
// provides verified startup admission, and must not replay a post.
template<class Store>
class MediaChain {
public:
    explicit MediaChain(Store& store) : owner_(store) {}
    MediaChain(const MediaChain&)=delete;
    MediaChain& operator=(const MediaChain&)=delete;
    bool configure(const IPv4& meter,std::uint64_t boot,std::int64_t chat,
                   std::uint64_t bot,bool opt_in,std::uint64_t now) {
        if (configured_ || locked_ || !opt_in || !private_target(meter) ||
            !boot || !bot || bot>bot_id_max || chat>=0 ||
            chat < -static_cast<std::int64_t>(bot_id_max)) return false;
        if (!owner_.load(now) || !owner_.scope_matches(boot,chat,bot,DeliveryKind::photo)) {
            locked_=true; return false;
        }
        meter_=meter; boot_=boot; chat_=chat; last_=now; configured_=true;
        return true;
    }
    template<class Driver>
    ChainResult step(Driver& driver,BoundMeasurement sample,const BoundReport& report,
                     std::uint64_t now,bool admitted) {
        if (locked_ || owner_.locked()) return ChainResult::locked;
        if (!configured_) return ChainResult::idle;
        if (now<last_) return lock();
        last_=now;
        if (owner_.waiting_for_admin()) return ChainResult::waiting;
        const auto p=voltage_projection(meter_,sample,now,admitted);
        if (!p.context.admitted) return ChainResult::idle;
        // Photo reports are only for "power is on"; other states post nothing.
        if (p.context.current!=MainsState::present) return ChainResult::idle;
        ReportSnapshot image{};
        if (!capture_report(report,sample,boot_,image)) return ChainResult::idle;
        if (p.context.event_sequence==sent_sequence_ && image.same(sent_))
            return ChainResult::idle;
        const auto plan=owner_.prepare(p.context,boot_,chat_,now);
        switch (plan.action) {
        case DeliveryAction::none: return ChainResult::idle;
        case DeliveryAction::reconcile: return lock();
        case DeliveryAction::persist_then_send: return transmit(driver,plan.next,image);
        }
        return lock();
    }
    // Same as DeliveryChain::resolve_create: the admin's /sent or /resend.
    bool resolve_create(bool posted,std::string_view code,std::uint64_t now) {
        if (!configured_ || locked_ || now<last_) return false;
        last_=now;
        return owner_.resolve_create(posted,code,now);
    }
private:
    ChainResult lock() { locked_=true; return ChainResult::locked; }
    template<class Driver>
    ChainResult transmit(Driver& driver,const DeliveryState& pending,const ReportSnapshot& image) {
        MediaRequest request{};
        if (!make_media_request(pending,request)) return lock();
        // Owner already performed commit and exact readback. Driver is
        // synchronous and borrows the immutable report only for this call.
        const auto response=driver.post(request,image.view());
        const auto now=driver.now_ms();
        if (now<last_) return lock();
        last_=now;
        const auto reply=decode_bot_reply(response.body,response.status,
                                          response.authenticated_complete,pending);
        if (!owner_.accept(pending.attempt,reply,now) || owner_.locked()) return lock();
        if (owner_.waiting_for_admin()) return ChainResult::waiting;
        if (reply.outcome!=RetryResult::accepted && reply.outcome!=RetryResult::unchanged)
            return ChainResult::cooldown;  // not sent; tried again after the pause
        sent_=image; sent_sequence_=pending.pending_sequence;
        return ChainResult::delivered;
    }
    DeliveryOwner<Store> owner_;
    IPv4 meter_{};
    std::uint64_t boot_=0,last_=0,sent_sequence_=0;
    std::int64_t chat_=0;
    ReportSnapshot sent_{};
    bool configured_=false,locked_=false;
};
}
