#include "history_segment.hpp"

namespace powerwatch::graphics {
namespace {
bool scoped(const MinuteRecord& record,const IPv4& meter,std::uint64_t boot) {
    return record.meter==meter && record.boot==boot && valid_minute_record(record);
}
}
SegmentPlan plan_history_segment(const IPv4& meter,std::uint64_t boot,
                                 const MinuteRecord& next,const MinuteRecord* last,
                                 std::uint32_t current_count) {
    if (!scoped(next,meter,boot)) return {};
    const auto index=next.minute.start_ms/segment_duration_ms;
    if (!last) return current_count?SegmentPlan{}:SegmentPlan{SegmentAction::create,index};
    if (!scoped(*last,meter,boot) || !current_count || current_count>segment_minutes ||
        next.minute.start_ms<=last->minute.start_ms) return {};
    const auto last_minute=(last->minute.start_ms%segment_duration_ms)/minute_ms;
    if (current_count>last_minute+1) return {};
    const auto previous_index=last->minute.start_ms/segment_duration_ms;
    if (index>previous_index) return {SegmentAction::rotate,index};
    if (index!=previous_index || current_count==segment_minutes) return {};
    return {SegmentAction::append,index};
}
}
