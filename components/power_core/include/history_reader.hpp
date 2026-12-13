#pragma once
#include "history_segment.hpp"
#include <algorithm>
#include <cstdio>

namespace powerwatch {

enum class HistoryReadState {
    extent_complete, early_eof, io_error, rejected, invalid_input,
    in_progress, cancelled
};
struct HistoryReadResult {
    HistoryReadState state=HistoryReadState::invalid_input;
    SegmentInspection inspection{};
    std::size_t bytes_read=0;
};
constexpr std::size_t history_reader_max_extent=1024U*1024U;

// Caller owns a stable read-only stream at segment start for the entire
// session. Each step requests at most one 256-byte chunk. It does not
// bound the blocking time of fread or its internal buffering.
class HistoryReadSession {
public:
    HistoryReadSession(std::FILE* file,const HistoryScope& scope,
                       std::size_t extent):
        file_(file),extent_(extent),segment_(scope,extent) {
        active_=file && extent>=24 && extent<=history_reader_max_extent
            && valid_history_scope(scope);
        if (active_) result_.state=HistoryReadState::in_progress;
    }

    HistoryReadSession(const HistoryReadSession&)=delete;
    HistoryReadSession& operator=(const HistoryReadSession&)=delete;

    bool active() const { return active_; }
    HistoryReadResult result() const { return result_; }

    // Single-owner cancellation between steps, not a concurrent interrupt.
    bool cancel() {
        if (!active_) return false;
        finish(HistoryReadState::cancelled);
        return true;
    }

    // True means another step is needed. Terminal calls do not read.
    bool step() {
        if (!active_) return false;
        std::array<std::uint8_t,256> chunk{};
        const auto requested=std::min(chunk.size(),extent_-result_.bytes_read);
        const auto count=std::fread(chunk.data(),1,requested,file_);
        result_.bytes_read+=count;
        if (std::ferror(file_)) return finish(HistoryReadState::io_error);
        if (count && !segment_.feed(chunk.data(),count))
            return finish(HistoryReadState::rejected);
        if (count<requested)
            return finish(std::feof(file_)?HistoryReadState::early_eof:
                HistoryReadState::io_error);
        if (result_.bytes_read==extent_)
            return finish(HistoryReadState::extent_complete);
        return true;
    }

private:
    bool finish(HistoryReadState state) {
        result_.state=state;
        result_.inspection=segment_.finish();
        active_=false;
        return false;
    }

    std::FILE* file_;
    std::size_t extent_;
    HistorySegment segment_;
    HistoryReadResult result_{};
    bool active_=false;
};

// Synchronous compatibility adapter; no change to the declared extent contract.
// extent_complete describes I/O, not journal validity or actual EOF.
inline HistoryReadResult inspect_history_file(std::FILE* file,
    const HistoryScope& scope,std::size_t extent) {
    HistoryReadSession session(file,scope,extent);
    while (session.step()) {}
    return session.result();
}

}
