#include "history_sdk_task.hpp"
#include <cassert>
#include <initializer_list>
#include <vector>

struct tskTaskControlBlock {};
static tskTaskControlBlock first,second;
static TaskHandle_t caller=&first;
static std::vector<std::int64_t> samples;
static std::size_t used=0,stack_calls=0;

TaskHandle_t xTaskGetCurrentTaskHandle() { return caller; }
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t task) {
    assert(!task && caller==&first);
    ++stack_calls;
    return 2048;
}
std::int64_t esp_timer_get_time() {
    assert(used<samples.size());
    return samples[used++];
}

using namespace powerwatch;
using Poll=HistoryOwnerPoll;
static const HistoryScope scope{{192,168,1,10},42};

static void clock_values(std::initializer_list<std::int64_t> values) {
    samples=values;
    used=0;
}

static OwnedHistoryFile fixture() {
    OwnedHistoryFile file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord row{};
    assert(encode_history_header(scope,header));
    assert(encode_history_record({1,{2300,0,0},3},row));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    std::rewind(file.get());
    return file;
}

static void owner_and_stack() {
    caller=&first;
    clock_values({100000,101000,104000});
    HistorySdkTask task(fixture(),scope,20,5);
    assert(used==1);
    caller=&second;
    HistoryDispatchResult view{};
    bool qualified=true;
    std::size_t bytes=123;
    assert(task.poll(true)==Poll::foreign && used==1);
    assert(!task.result(view,qualified) && !qualified);
    assert(!task.stack_high_water(bytes) && bytes==0 && stack_calls==0);
    caller=&first;
    assert(task.stack_high_water(bytes) && bytes==2048 && stack_calls==1);
    assert(task.poll()==Poll::terminal && used==3);
    assert(task.result(view,qualified) && qualified && view.qualified());
    assert(view.last_call_ms==3 && view.service.steps==1);
}

static void clock_errors() {
    caller=&first;
    HistoryDispatchResult view{};
    bool qualified=true;
    clock_values({-1});
    HistorySdkTask bad(fixture(),scope,20,5);
    assert(bad.poll()==Poll::invalid_clock && used==1);
    assert(bad.result(view,qualified) && !qualified);
    assert(view.timing==HistoryTiming::clock_error);
    assert(view.service.steps==0 && view.service.task.close_ok);
    clock_values({100999,100001});
    HistorySdkTask rollback(fixture(),scope,20,5);
    assert(rollback.poll()==Poll::invalid_clock && used==2);
    assert(rollback.result(view,qualified) && !qualified);
    assert(view.service.steps==0 && view.service.task.close_ok);
}

static void absent_owner() {
    caller=nullptr;
    clock_values({});
    HistorySdkTask missing(fixture(),scope,20,5);
    assert(missing.poll()==Poll::foreign && used==0);
    HistoryDispatchResult view{};
    bool qualified=true;
    assert(!missing.result(view,qualified) && !qualified);
    caller=&first;
    assert(missing.poll()==Poll::foreign);
}

int main() {
    owner_and_stack();
    clock_errors();
    absent_owner();
    static_assert(sizeof(HistorySdkTask)<=1024,"SDK owner object budget");
    std::printf("History SDK task: PASS, host state %zu bytes\n",
                sizeof(HistorySdkTask));
}
