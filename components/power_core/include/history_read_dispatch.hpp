#pragma once
#include "history_read_service.hpp"
#include <algorithm>

namespace powerwatch {

enum class HistoryTiming { valid, expired, clock_error };

struct HistoryDispatchResult {
    HistoryServiceResult service{};
    HistoryTiming timing=HistoryTiming::valid;
    std::uint64_t last_call_ms=0,max_call_ms=0;

    bool qualified() const {
        return timing==HistoryTiming::valid &&
            service.state==HistoryServiceState::completed;
    }
};

// Single-owner measurement adapter. Clock must return boot-local,
// monotonic uint64 milliseconds and must not throw. No task creation.
// The supplied start precedes stream initialization. Measurements
// cover service ticks, not construction or post-observation cleanup.
class HistoryReadDispatch {
public:
    HistoryReadDispatch(OwnedHistoryFile file,const HistoryScope& scope,
                        std::uint64_t start,std::uint64_t budget,
                        std::uint64_t interval):
        service_(std::move(file),scope,start,budget,interval),
        start_(start),budget_(budget),last_seen_(start) {}

    HistoryReadDispatch(const HistoryReadDispatch&)=delete;
    HistoryReadDispatch& operator=(const HistoryReadDispatch&)=delete;

    bool active() const {
        return timing_==HistoryTiming::valid && service_.active();
    }

    HistoryDispatchResult result() const {
        return {service_.result(),timing_,last_call_,max_call_};
    }

    template<class Clock>
    void poll(Clock& clock,bool cancel=false) {
        if (!active()) return;
        const std::uint64_t before=clock();
        if (before<last_seen_) {
            stop(HistoryTiming::clock_error,last_seen_);
            return;
        }
        service_.tick(before,cancel);
        const std::uint64_t after=clock();
        if (after<before) {
            stop(HistoryTiming::clock_error,before);
            return;
        }
        last_seen_=after;
        last_call_=after-before;
        max_call_=std::max(max_call_,last_call_);
        if (after-start_>=budget_) stop(HistoryTiming::expired,after);
    }

private:
    void stop(HistoryTiming timing,std::uint64_t now) {
        timing_=timing;
        // Cancellation closes an active task but cannot rewind a completed
        // read. Its result remains diagnostic and is never qualified here.
        if (service_.active()) service_.tick(now,true);
    }

    HistoryReadService service_;
    std::uint64_t start_,budget_,last_seen_,last_call_=0,max_call_=0;
    HistoryTiming timing_=HistoryTiming::valid;
};

}
