#pragma once
#include "history_read_dispatch.hpp"
#include <cstdint>

namespace powerwatch {

// Single-task adapter. A foreign caller must not access the dispatch.
// This is an identity check, not a mutex or a task lifetime guarantee.
enum class HistoryOwnerPoll { foreign, invalid_clock, active, terminal };

class HistoryTaskAdapter {
public:
    HistoryTaskAdapter(OwnedHistoryFile file,const HistoryScope& scope,
                       std::uintptr_t owner,std::uint64_t start_ms,
                       std::uint64_t budget_ms,std::uint64_t interval_ms):
        owner_(owner),
        dispatch_(std::move(file),scope,start_ms,owner?budget_ms:0,interval_ms),
        last_ms_(start_ms) {}

    HistoryTaskAdapter(const HistoryTaskAdapter&)=delete;
    HistoryTaskAdapter& operator=(const HistoryTaskAdapter&)=delete;

    // Signed microseconds mirror the ESP timer. Never cast a negative
    // clock to an unsigned deadline. Invalid samples latch qualification
    // failure and cause cancellation at the next safe boundary.
    template<class Clock>
    HistoryOwnerPoll poll(std::uintptr_t caller,Clock& clock,bool cancel=false) {
        if (!owner_ || caller!=owner_) return HistoryOwnerPoll::foreign;
        if (clock_invalid_) return HistoryOwnerPoll::invalid_clock;
        if (!dispatch_.active()) return HistoryOwnerPoll::terminal;
        auto checked=[&]() -> std::uint64_t {
            const std::int64_t value=clock();
            if (value<0 || (have_sample_ && value<last_us_)) {
                clock_invalid_=true;
                return last_ms_;
            }
            have_sample_=true;
            last_us_=value;
            last_ms_=static_cast<std::uint64_t>(value)/1000;
            return last_ms_;
        };
        const auto before=checked();
        if (clock_invalid_) {
            cancel_at_last();
            return HistoryOwnerPoll::invalid_clock;
        }
        bool first=true;
        auto sample=[&]() -> std::uint64_t {
            if (first) {
                first=false;
                return before;
            }
            return checked();
        };
        dispatch_.poll(sample,cancel);
        if (clock_invalid_) {
            cancel_at_last();
            return HistoryOwnerPoll::invalid_clock;
        }
        return dispatch_.active()?HistoryOwnerPoll::active:HistoryOwnerPoll::terminal;
    }

    // Owner-only diagnostic access; not a thread-safe publication API.
    bool result(std::uintptr_t caller,HistoryDispatchResult& out,
                bool& qualified) const {
        out={};
        qualified=false;
        if (!owner_ || caller!=owner_) return false;
        out=dispatch_.result();
        if (clock_invalid_) out.timing=HistoryTiming::clock_error;
        qualified=out.qualified();
        return true;
    }

private:
    void cancel_at_last() {
        auto stable=[&]() { return last_ms_; };
        if (dispatch_.active()) dispatch_.poll(stable,true);
    }

    std::uintptr_t owner_;
    HistoryReadDispatch dispatch_;
    std::uint64_t last_ms_=0;
    std::int64_t last_us_=0;
    bool have_sample_=false,clock_invalid_=false;
};

}
