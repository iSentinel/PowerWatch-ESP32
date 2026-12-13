#include "history_read_dispatch.hpp"
#include <cassert>
#include <initializer_list>
#include <type_traits>
#include <vector>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};
using Timing=HistoryTiming;
using State=HistoryServiceState;

struct Clock {
    std::vector<std::uint64_t> values;
    std::size_t used=0;
    Clock(std::initializer_list<std::uint64_t> input):values(input) {}
    std::uint64_t operator()() {
        assert(used<values.size());
        return values[used++];
    }
};

static OwnedHistoryFile fixture(unsigned rows=64) {
    OwnedHistoryFile file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord row{};
    assert(encode_history_header(scope,header));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    for (unsigned i=1;i<=rows;++i) {
        assert(encode_history_record({i,{2300,0,0},3},row));
        assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    }
    std::rewind(file.get());
    return file;
}

static void normal() {
    HistoryReadDispatch dispatch(fixture(1),scope,100,20,5);
    Clock clock{101,104};
    dispatch.poll(clock);
    const auto view=dispatch.result();
    assert(view.qualified() && view.timing==Timing::valid);
    assert(view.service.steps==1 && view.last_call_ms==3 && view.max_call_ms==3);
    assert(view.service.task.close_ok && !dispatch.active());
    dispatch.poll(clock);
    assert(clock.used==2);
}

static void terminal_overrun() {
    for (auto after:{120ULL,121ULL}) {
        HistoryReadDispatch dispatch(fixture(1),scope,100,20,5);
        Clock clock{119,after};
        dispatch.poll(clock);
        const auto view=dispatch.result();
        assert(view.service.state==State::completed && view.service.task.close_ok);
        assert(view.timing==Timing::expired && !view.qualified());
        assert(!dispatch.active() && view.last_call_ms==after-119);
        dispatch.poll(clock);
        assert(clock.used==2);
    }
}

static void active_overrun() {
    HistoryReadDispatch dispatch(fixture(),scope,0,10,5);
    Clock clock{0,11};
    dispatch.poll(clock);
    const auto view=dispatch.result();
    assert(view.timing==Timing::expired && !view.qualified());
    assert(view.service.state==State::stopped && view.service.task.close_ok);
    assert(view.service.steps==1 && view.service.task.inspection.read.bytes_read==256);
    dispatch.poll(clock);
    assert(clock.used==2);
}

static void clock_regression() {
    HistoryReadDispatch before(fixture(),scope,10,100,5);
    Clock first{10,12,11};
    before.poll(first);
    before.poll(first);
    assert(before.result().timing==Timing::clock_error);
    assert(before.result().service.steps==1 && before.result().service.task.close_ok);
    assert(!before.active() && first.used==3);
    HistoryReadDispatch after(fixture(1),scope,10,100,5);
    Clock second{11,10};
    after.poll(second);
    assert(after.result().service.state==State::completed);
    assert(after.result().timing==Timing::clock_error && !after.result().qualified());
    assert(!after.active());
}

static void wait_and_cancel() {
    HistoryReadDispatch dispatch(fixture(),scope,0,100,10);
    Clock clock{0,3,4,5,7,9};
    dispatch.poll(clock);
    dispatch.poll(clock);
    assert(dispatch.result().service.steps==1);
    assert(dispatch.result().last_call_ms==1 && dispatch.result().max_call_ms==3);
    dispatch.poll(clock,true);
    const auto view=dispatch.result();
    assert(view.service.state==State::stopped && view.service.task.close_ok);
    assert(view.service.reason==HistoryStepDecision::cancelled);
    assert(view.timing==Timing::valid && !view.qualified());
    assert(view.last_call_ms==2 && view.max_call_ms==3);
}

static void expired_before_first() {
    HistoryReadDispatch dispatch(fixture(),scope,0,10,5);
    Clock clock{10,11};
    dispatch.poll(clock);
    const auto view=dispatch.result();
    assert(view.timing==Timing::expired && view.service.steps==0);
    assert(view.service.task.close_ok && !view.qualified());
    HistoryReadDispatch invalid({},scope,0,10,5);
    Clock unused{};
    invalid.poll(unused);
    assert(!invalid.active() && !invalid.result().qualified() && unused.used==0);
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryReadDispatch>::value);
    static_assert(sizeof(HistoryReadDispatch)<=896,"dispatch object budget");
    normal();
    terminal_overrun();
    active_overrun();
    clock_regression();
    wait_and_cancel();
    expired_before_first();
    std::printf("History dispatch: PASS, host state %zu bytes\n",
                sizeof(HistoryReadDispatch));
}
