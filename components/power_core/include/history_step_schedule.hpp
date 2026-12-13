#pragma once
#include <cstdint>

namespace powerwatch {

// Single-task, boot-local policy; never reads or closes a stream.
// A step decision reserves one caller-driven chunk, not completion.
enum class HistoryStepDecision {
    wait, step, cancelled, expired, clock_error, invalid, finished
};

class HistoryStepSchedule {
public:
    HistoryStepSchedule(std::uint64_t start_ms,std::uint64_t budget_ms,
                        std::uint64_t interval_ms):
        start_(start_ms),budget_(budget_ms),interval_(interval_ms),
        last_seen_(start_ms),last_step_(start_ms) {
        if (!budget_ || !interval_) terminal_=HistoryStepDecision::invalid;
    }

    HistoryStepSchedule(const HistoryStepSchedule&)=delete;
    HistoryStepSchedule& operator=(const HistoryStepSchedule&)=delete;

    HistoryStepDecision next(std::uint64_t now_ms,bool cancel=false) {
        if (terminal_!=HistoryStepDecision::wait) return terminal_;
        if (now_ms<last_seen_) return stop(HistoryStepDecision::clock_error);
        last_seen_=now_ms;
        if (cancel) return stop(HistoryStepDecision::cancelled);
        if (now_ms-start_>=budget_) return stop(HistoryStepDecision::expired);
        if (started_ && now_ms-last_step_<interval_)
            return HistoryStepDecision::wait;
        last_step_=now_ms;
        started_=true;
        return HistoryStepDecision::step;
    }

    // Owner calls this when the underlying task has terminated.
    void finish() {
        if (terminal_==HistoryStepDecision::wait)
            stop(HistoryStepDecision::finished);
    }

private:
    HistoryStepDecision stop(HistoryStepDecision state) {
        terminal_=state;
        return state;
    }

    std::uint64_t start_,budget_,interval_,last_seen_,last_step_;
    bool started_=false;
    HistoryStepDecision terminal_=HistoryStepDecision::wait;
};

}
