#pragma once
#include "history_read_task.hpp"
#include "history_step_schedule.hpp"

namespace powerwatch {

enum class HistoryServiceState { running, completed, stopped, faulted };

struct HistoryServiceResult {
    HistoryServiceState state=HistoryServiceState::faulted;
    HistoryStepDecision reason=HistoryStepDecision::finished;
    HistoryTaskResult task{};
    std::size_t steps=0;
};

// Single-owner, caller-driven service. No task creation or file acquisition.
// The transferred stream must already be read-only and exclusive. All calls
// are serialized. Timestamps are observations before calls, not I/O deadlines.
class HistoryReadService {
public:
    HistoryReadService(OwnedHistoryFile file,const HistoryScope& scope,
                       std::uint64_t start,std::uint64_t budget,
                       std::uint64_t interval):
        schedule_(start,budget,interval),task_(std::move(file),scope) {
        if (!task_.active()) complete();
        else if (!budget || !interval) stop(schedule_.next(start));
    }

    HistoryReadService(const HistoryReadService&)=delete;
    HistoryReadService& operator=(const HistoryReadService&)=delete;

    bool active() const { return state_==HistoryServiceState::running; }

    HistoryServiceResult result() const {
        return {state_,reason_,task_.result(),steps_};
    }

    // A call permits at most one chunk; a stopped service never reads again.
    HistoryServiceState tick(std::uint64_t now,bool cancel=false) {
        if (!active()) return state_;
        const auto decision=schedule_.next(now,cancel);
        if (decision==HistoryStepDecision::step) {
            ++steps_;
            if (!task_.step()) complete();
        } else if (decision!=HistoryStepDecision::wait) {
            stop(decision);
        }
        return state_;
    }

private:
    void complete() {
        schedule_.finish();
        reason_=HistoryStepDecision::finished;
        state_=task_.result().state==HistoryTaskState::completed?
            HistoryServiceState::completed:HistoryServiceState::faulted;
    }

    void stop(HistoryStepDecision reason) {
        reason_=reason;
        const bool consumed=task_.cancel();
        state_=consumed && task_.result().state==HistoryTaskState::cancelled?
            HistoryServiceState::stopped:HistoryServiceState::faulted;
    }

    HistoryStepSchedule schedule_;
    HistoryReadTask task_;
    HistoryServiceState state_=HistoryServiceState::running;
    HistoryStepDecision reason_=HistoryStepDecision::wait;
    std::size_t steps_=0;
};

}
