#include "history_inspection_owner.hpp"
#include <cassert>
#include <type_traits>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};

static SizedHistoryInspection clean() {
    SizedHistoryInspection view{};
    view.extent=ExtentState::unchanged;
    view.before=view.after={true,48};
    view.read.state=HistoryReadState::extent_complete;
    view.read.bytes_read=48;
    view.read.inspection.header=SegmentHeaderState::matched;
    view.read.inspection.valid_bytes=48;
    view.read.inspection.records.records=1;
    return view;
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryInspectionOwner>::value);
    HistoryInspectionOwner first,second;
    HistoryInspectionOwner::Claim a{},b{},blocked{};
    assert(!first.begin(a));
    assert(!first.enable({scope.meter,0}));
    assert(first.enable(scope));
    assert(!first.enable(scope));
    assert(first.begin(a));
    assert(!first.begin(blocked));
    assert(!first.disable());
    assert(second.enable(scope) && second.begin(b));
    assert(!first.finish(b,clean()));
    auto wrong=a;
    ++wrong.scope.boot_id;
    assert(!first.finish(wrong,clean()));
    assert(first.finish(a,clean()));
    assert(!first.finish(a,clean()));
    assert(first.disable());
    assert(first.enable({scope.meter,43}));
    assert(first.begin(blocked));
    assert(blocked.sequence>a.sequence);
    assert(!first.finish(a,clean()));
    auto partial=clean();
    partial.read.inspection.records.tail=HistoryTail::partial;
    assert(first.finish(blocked,partial));
    assert(first.state()==InspectionOwnerState::faulted);
    assert(!first.begin(a) && !first.disable() && !first.enable(scope));
    assert(second.finish(b,clean()));
    assert(second.state()==InspectionOwnerState::idle);
    std::puts("History inspection owner: PASS (exclusive claims and fault latch)");
}
