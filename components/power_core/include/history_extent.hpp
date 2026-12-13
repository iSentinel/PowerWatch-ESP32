#pragma once
#include "history_reader.hpp"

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

// Caller must exclude writers and keep the file/scope stable throughout.
// A matching size is only an observation, not a lock or a content identity.
inline SizedHistoryInspection inspect_sized_history_file(std::FILE* file,
                                                         const HistoryScope& scope) {
    SizedHistoryInspection result{};
    if (!file || !valid_history_scope(scope) || std::ftell(file)!=0) {
        result.extent=ExtentState::invalid;
        return result;
    }
    result.before=observe_history_extent(file);
    result.extent=compare_history_extents(result.before,result.before);
    if (result.extent!=ExtentState::unchanged) return result;
    result.read=inspect_history_file(file,scope,result.before.bytes);
    result.after=observe_history_extent(file);
    result.extent=compare_history_extents(result.before,result.after);
    return result;
}

}
