#include "history_task_adapter.hpp"
#include "esp_timer.h"
#include <cassert>
#include <initializer_list>
#include <vector>

using namespace powerwatch;
using Poll=HistoryOwnerPoll;
static const HistoryScope scope{{192,168,1,10},42};
static constexpr std::uintptr_t owner=7;
static std::vector<std::int64_t> samples;
static std::size_t used=0;

std::int64_t esp_timer_get_time() {
    assert(used<samples.size());
    return samples[used++];
}

static void clock_values(std::initializer_list<std::int64_t> values) {
    samples=values;
    used=0;
}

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

static void owner_tests() {
    HistoryTaskAdapter adapter(fixture(1),scope,owner,100,20,5);
    auto clock=esp_timer_get_time;
    HistoryDispatchResult result{};
    bool qualified=true;
    clock_values({});
    assert(adapter.poll(8,clock,true)==Poll::foreign && used==0);
    assert(!adapter.result(8,result,qualified) && !qualified);
    clock_values({101000,104999});
    assert(adapter.poll(owner,clock)==Poll::terminal && used==2);
    assert(adapter.result(owner,result,qualified) && qualified);
    assert(result.last_call_ms==3 && result.service.steps==1);
    assert(adapter.poll(owner,clock)==Poll::terminal && used==2);
}

static void invalid_clock_tests() {
    auto clock=esp_timer_get_time;
    HistoryDispatchResult view{};
    bool qualified=true;
    HistoryTaskAdapter before(fixture(),scope,owner,100,20,5);
    clock_values({-1});
    assert(before.poll(owner,clock)==Poll::invalid_clock && used==1);
    assert(before.result(owner,view,qualified) && !qualified);
    assert(view.service.steps==0 && view.service.task.close_ok);
    assert(before.poll(owner,clock)==Poll::invalid_clock && used==1);
    HistoryTaskAdapter after(fixture(1),scope,owner,100,20,5);
    clock_values({101000,-1});
    assert(after.poll(owner,clock)==Poll::invalid_clock && used==2);
    assert(after.result(owner,view,qualified) && !qualified);
    assert(!view.qualified() && view.timing==HistoryTiming::clock_error);
    assert(view.service.state==HistoryServiceState::completed);
    HistoryTaskAdapter active(fixture(),scope,owner,0,100,5);
    clock_values({0,-1});
    assert(active.poll(owner,clock)==Poll::invalid_clock);
    assert(active.result(owner,view,qualified) && !qualified);
    assert(view.service.steps==1 && view.service.task.close_ok);
    assert(view.service.state==HistoryServiceState::stopped);
}

static void submillisecond_regression() {
    auto clock=esp_timer_get_time;
    HistoryTaskAdapter adapter(fixture(1),scope,owner,100,20,5);
    clock_values({101999,101001});
    assert(adapter.poll(owner,clock)==Poll::invalid_clock);
    HistoryDispatchResult view{};
    bool qualified=true;
    assert(adapter.result(owner,view,qualified));
    assert(!qualified && !view.qualified());
    assert(view.timing==HistoryTiming::clock_error);
    assert(view.service.task.close_ok && view.service.steps==1);
}

static void deadline_and_zero_owner() {
    auto clock=esp_timer_get_time;
    HistoryDispatchResult view{};
    bool qualified=true;
    HistoryTaskAdapter expired(fixture(1),scope,owner,100,20,5);
    clock_values({119000,120000});
    assert(expired.poll(owner,clock)==Poll::terminal);
    assert(expired.result(owner,view,qualified) && !qualified);
    assert(view.timing==HistoryTiming::expired);
    HistoryTaskAdapter missing(fixture(),scope,0,100,20,5);
    clock_values({});
    assert(missing.poll(0,clock)==Poll::foreign && used==0);
    assert(!missing.result(0,view,qualified) && !qualified);
}

int main() {
    owner_tests();
    invalid_clock_tests();
    submillisecond_regression();
    deadline_and_zero_owner();
    static_assert(sizeof(HistoryTaskAdapter)<=960,"task adapter budget");
    std::printf("History task adapter: PASS, host state %zu bytes\n",
                sizeof(HistoryTaskAdapter));
}
