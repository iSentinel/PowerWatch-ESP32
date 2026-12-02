#pragma once
#include "minute_record.hpp"

namespace powerwatch::graphics {
constexpr std::uint32_t segment_minutes=1440;
constexpr std::uint64_t segment_duration_ms=std::uint64_t{segment_minutes}*minute_ms;
constexpr std::uint32_t segment_max_bytes=segment_minutes*MinuteBytes{}.size();

enum class SegmentAction { reject, create, append, rotate };
struct SegmentPlan {
    SegmentAction action=SegmentAction::reject;
    std::uint64_t index=0;
};
// Pure policy for a verified current segment, not a filesystem operation.
// Last is null only for an empty cursor. No deletion or durable UTC claim.
SegmentPlan plan_history_segment(const IPv4& meter,std::uint64_t boot,
                                 const MinuteRecord& next,const MinuteRecord* last,
                                 std::uint32_t current_count);
}
