#pragma once
#include "history_reader.hpp"
#include <optional>

namespace powerwatch {

enum class ExtentState { unavailable, invalid, unchanged, changed };
struct HistoryExtent {
    bool available=false;
    std::size_t bytes=0;
};
struct SizedHistoryInspection {
    ExtentState extent=ExtentState::unavailable;
    HistoryExtent before{},after{};
    HistoryReadResult read{};
};

// Observe the logical extent of a seekable, caller-owned read-only stream.
// Preserve position on success; never assume that size establishes stability.
inline HistoryExtent observe_history_extent(std::FILE* file) {
    if (!file || std::ferror(file)) return {};
    std::fpos_t position{};
    if (std::fgetpos(file,&position)!=0) return {};
    const bool sought=std::fseek(file,0,SEEK_END)==0;
    const long end=sought?std::ftell(file):-1;
    if (std::fsetpos(file,&position)!=0 || end<0) return {};
    if (static_cast<std::uintmax_t>(end)>SIZE_MAX) return {};
    return {true,static_cast<std::size_t>(end)};
}

inline ExtentState compare_history_extents(const HistoryExtent& before,
                                           const HistoryExtent& after) {
    if (!before.available || !after.available) return ExtentState::unavailable;
    if (before.bytes<24 || before.bytes>history_reader_max_extent)
        return ExtentState::invalid;
    return before.bytes==after.bytes?ExtentState::unchanged:ExtentState::changed;
}

// The caller owns the stable, exclusively accessed read-only stream until
// termination/destruction. All calls are serialized by the same task.
class SizedHistoryReadSession {
public:
    SizedHistoryReadSession(std::FILE* file,const HistoryScope& scope):
        file_(file) {
        if (!file || !valid_history_scope(scope) || std::ftell(file)!=0) {
            result_.extent=ExtentState::invalid;
            return;
        }
        result_.before=observe_history_extent(file);
        const auto state=compare_history_extents(result_.before,result_.before);
        if (state!=ExtentState::unchanged) {
            result_.extent=state;
            return;
        }
        session_.emplace(file,scope,result_.before.bytes);
        result_.read=session_->result();
    }

    SizedHistoryReadSession(const SizedHistoryReadSession&)=delete;
    SizedHistoryReadSession& operator=(const SizedHistoryReadSession&)=delete;

    bool active() const { return session_ && session_->active(); }
    SizedHistoryInspection result() const { return result_; }

    bool step() {
        if (!active()) return false;
        const bool more=session_->step();
        result_.read=session_->result();
        if (!more) {
            result_.after=observe_history_extent(file_);
            result_.extent=compare_history_extents(result_.before,result_.after);
        }
        return more;
    }

    // No additional I/O on cancellation. A cancelled view remains unqualified.
    bool cancel() {
        if (!active()) return false;
        if (!session_->cancel()) return false;
        result_.read=session_->result();
        return true;
    }

private:
    std::FILE* file_;
    std::optional<HistoryReadSession> session_;
    SizedHistoryInspection result_{};
};

// The synchronous API uses the same incremental extent checks.
inline SizedHistoryInspection inspect_sized_history_file(std::FILE* file,
                                                         const HistoryScope& scope) {
    SizedHistoryReadSession session(file,scope);
    while (session.step()) {}
    return session.result();
}

}
