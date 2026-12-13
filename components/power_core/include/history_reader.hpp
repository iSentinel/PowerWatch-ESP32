#pragma once
#include "history_segment.hpp"
#include <algorithm>
#include <cstdio>

namespace powerwatch {

enum class HistoryReadState {
    extent_complete, early_eof, io_error, rejected, invalid_input
};
struct HistoryReadResult {
    HistoryReadState state=HistoryReadState::invalid_input;
    SegmentInspection inspection{};
    std::size_t bytes_read=0;
};
constexpr std::size_t history_reader_max_extent=1024U*1024U;

// Caller owns a stable read-only stream positioned at segment start.
// Inspect exactly the declared extent, never probe beyond it.
// extent_complete describes I/O, not journal validity or actual EOF.
inline HistoryReadResult inspect_history_file(std::FILE* file,
    const HistoryScope& scope,std::size_t extent) {
    HistoryReadResult result{};
    if (!file || extent<24 || extent>history_reader_max_extent ||
        !valid_history_scope(scope)) return result;
    HistorySegment segment(scope,extent);
    std::array<std::uint8_t,256> chunk{};
    result.state=HistoryReadState::extent_complete;
    while (result.bytes_read<extent) {
        const auto requested=std::min(chunk.size(),extent-result.bytes_read);
        const auto count=std::fread(chunk.data(),1,requested,file);
        result.bytes_read+=count;
        if (std::ferror(file)) {
            result.state=HistoryReadState::io_error;
            break;
        }
        if (count && !segment.feed(chunk.data(),count)) {
            result.state=HistoryReadState::rejected;
            break;
        }
        if (count<requested) {
            result.state=std::feof(file)?HistoryReadState::early_eof:
                HistoryReadState::io_error;
            break;
        }
    }
    result.inspection=segment.finish();
    return result;
}

}
