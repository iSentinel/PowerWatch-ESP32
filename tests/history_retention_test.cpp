#include "history_retention.hpp"
#include <cassert>
#include <limits>

using namespace powerwatch;

static SizedHistoryInspection clean(std::size_t bytes) {
    SizedHistoryInspection view{};
    view.extent=ExtentState::unchanged;
    view.before=view.after={true,bytes};
    view.read.state=HistoryReadState::extent_complete;
    view.read.bytes_read=bytes;
    view.read.inspection.header=SegmentHeaderState::matched;
    view.read.inspection.valid_bytes=bytes;
    view.read.inspection.records.records=(bytes-24)/24;
    return view;
}

int main() {
    HistoryRetention policy{};
    auto view=clean(48);
    const auto plenty=std::numeric_limits<std::uint64_t>::max();
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::disabled);
    policy.enabled=true;
    policy.segment_limit=72;
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::append);
    assert(advise_history_storage(policy,&view,policy.free_reserve+23)==HistoryAdvice::no_space);
    assert(advise_history_storage(policy,&view,policy.free_reserve+24)==HistoryAdvice::append);
    assert(advise_history_storage(policy,nullptr,policy.free_reserve+47)==HistoryAdvice::no_space);
    assert(advise_history_storage(policy,nullptr,policy.free_reserve+48)==HistoryAdvice::new_segment);
    view=clean(72);
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::new_segment);
    assert(advise_history_storage(policy,&view,0)==HistoryAdvice::no_space);
    view.read.inspection.records.tail=HistoryTail::partial;
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::inspect_required);
    view=clean(48);
    view.extent=ExtentState::changed;
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::inspect_required);
    view=clean(48);
    view.read.state=HistoryReadState::early_eof;
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::inspect_required);
    view=clean(48);
    view.read.inspection.header=SegmentHeaderState::rejected;
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::inspect_required);
    view=clean(48);
    view.read.inspection.records.records=0;
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::inspect_required);
    policy.segment_limit=47;
    assert(advise_history_storage(policy,&view,plenty)==HistoryAdvice::invalid);
    policy.segment_limit=history_reader_max_extent+1;
    assert(advise_history_storage(policy,nullptr,plenty)==HistoryAdvice::invalid);
    policy.segment_limit=72;
    policy.free_reserve=plenty;
    assert(advise_history_storage(policy,nullptr,plenty)==HistoryAdvice::no_space);
    std::puts("History retention: PASS (disabled default, rotation and free-space bounds)");
}
