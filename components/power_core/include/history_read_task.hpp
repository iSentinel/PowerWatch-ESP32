#pragma once
#include "history_retention.hpp"
#include <memory>
#include <utility>

namespace powerwatch {

struct HistoryFileCloser {
    void operator()(std::FILE* file) const { std::fclose(file); }
};
using OwnedHistoryFile=std::unique_ptr<std::FILE,HistoryFileCloser>;

enum class HistoryTaskState { reading, completed, cancelled, faulted };

struct HistoryTaskResult {
    HistoryTaskState state=HistoryTaskState::faulted;
    SizedHistoryInspection inspection{};
    bool close_ok=false;
};

// One-shot, single-task model. The caller transfers exclusive ownership of
// an already-open read-only stream. No open, mount, write or repair.
// Destruction abandons unfinished inspection and releases the stream.
class HistoryReadTask {
public:
    HistoryReadTask(OwnedHistoryFile file,const HistoryScope& scope):
        file_(std::move(file)) {
        session_.emplace(file_.get(),scope);
        if (session_->active()) result_.state=HistoryTaskState::reading;
        else finish(HistoryTaskState::faulted);
    }

    HistoryReadTask(const HistoryReadTask&)=delete;
    HistoryReadTask& operator=(const HistoryReadTask&)=delete;

    bool active() const { return result_.state==HistoryTaskState::reading; }
    HistoryTaskResult result() const {
        auto view=result_;
        if (active()) view.inspection=session_->result();
        return view;
    }

    // Return true only if another step is needed.
    bool step() {
        if (!active()) return false;
        if (session_->step()) return true;
        const auto state=complete_history_inspection(session_->result())?
            HistoryTaskState::completed:HistoryTaskState::faulted;
        finish(state);
        return false;
    }

    bool cancel() {
        if (!active() || !session_->cancel()) return false;
        finish(HistoryTaskState::cancelled);
        return true;
    }

private:
    void finish(HistoryTaskState state) {
        result_.inspection=session_->result();
        session_.reset();
        auto* stream=file_.release();
        result_.close_ok=stream && std::fclose(stream)==0;
        result_.state=result_.close_ok?state:HistoryTaskState::faulted;
    }

    OwnedHistoryFile file_;
    std::optional<SizedHistoryReadSession> session_;
    HistoryTaskResult result_{};
};

}
