#pragma once
#include "history_extent.hpp"

namespace powerwatch {

// Offline advice only. No file creation, deletion, repair or admission.
struct HistoryRetention {
    bool enabled=false;
    std::size_t segment_limit=history_reader_max_extent;
    std::uint64_t free_reserve=4ULL*1024*1024;
};
enum class HistoryAdvice { disabled, invalid, inspect_required,
                           no_space, append, new_segment };

inline bool valid_history_retention(const HistoryRetention& policy) {
    return policy.segment_limit>=48 &&
        policy.segment_limit<=history_reader_max_extent &&
        policy.free_reserve>=48;
}

inline bool complete_history_inspection(const SizedHistoryInspection& view) {
    return view.extent==ExtentState::unchanged &&
        view.before.available && view.after.available &&
        view.before.bytes==view.after.bytes &&
        view.before.bytes>=24 && view.before.bytes<=history_reader_max_extent &&
        view.read.state==HistoryReadState::extent_complete &&
        view.read.bytes_read==view.before.bytes &&
        view.read.inspection.header==SegmentHeaderState::matched &&
        view.read.inspection.records.tail==HistoryTail::clean &&
        view.read.inspection.valid_bytes==view.before.bytes &&
        (view.before.bytes-24)%24==0 &&
        view.read.inspection.records.records==(view.before.bytes-24)/24;
}

// A separately qualified owner supplies fresh free-space and scope evidence.
// A null view means no existing segment is selected, not a missing file proof.
inline HistoryAdvice advise_history_storage(const HistoryRetention& policy,
    const SizedHistoryInspection* view,std::uint64_t free_bytes) {
    if (!policy.enabled) return HistoryAdvice::disabled;
    if (!valid_history_retention(policy)) return HistoryAdvice::invalid;
    if (view && !complete_history_inspection(*view))
        return HistoryAdvice::inspect_required;
    const bool rotate=!view || view->before.bytes>policy.segment_limit-24;
    const std::uint64_t needed=rotate?48:24;
    if (free_bytes<policy.free_reserve ||
        free_bytes-policy.free_reserve<needed) return HistoryAdvice::no_space;
    return rotate?HistoryAdvice::new_segment:HistoryAdvice::append;
}

}
