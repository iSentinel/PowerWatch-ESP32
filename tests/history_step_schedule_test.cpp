#include "history_step_schedule.hpp"
#include "history_read_task.hpp"
#include <cassert>
#include <limits>

using namespace powerwatch;
using Decision=HistoryStepDecision;
static const HistoryScope scope{{192,168,1,10},42};

static OwnedHistoryFile fixture() {
    OwnedHistoryFile file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord row{};
    assert(encode_history_header(scope,header));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    for (std::uint64_t i=1;i<=64;++i) {
        assert(encode_history_record({i,{2300,0,0},3},row));
        assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    }
    std::rewind(file.get());
    return file;
}

static void timing_tests() {
    HistoryStepSchedule schedule(100,100,10);
    assert(schedule.next(100)==Decision::step);
    assert(schedule.next(100)==Decision::wait);
    assert(schedule.next(109)==Decision::wait);
    assert(schedule.next(110)==Decision::step);
    assert(schedule.next(180)==Decision::step);
    assert(schedule.next(180)==Decision::wait);
    assert(schedule.next(199)==Decision::step);
    assert(schedule.next(200)==Decision::expired);
    assert(schedule.next(201,true)==Decision::expired);
    schedule.finish();
    assert(schedule.next(201)==Decision::expired);
}

static void terminal_tests() {
    HistoryStepSchedule cancelled(0,100,10);
    assert(cancelled.next(0,true)==Decision::cancelled);
    assert(cancelled.next(10)==Decision::cancelled);
    HistoryStepSchedule reversed(100,100,10);
    assert(reversed.next(110)==Decision::step);
    assert(reversed.next(119)==Decision::wait);
    assert(reversed.next(118)==Decision::clock_error);
    assert(reversed.next(120)==Decision::clock_error);
    HistoryStepSchedule invalid(0,0,10),zero_interval(0,100,0);
    assert(invalid.next(0)==Decision::invalid);
    assert(zero_interval.next(0)==Decision::invalid);
    HistoryStepSchedule finished(0,100,10);
    finished.finish();
    assert(finished.next(0)==Decision::finished);
    const auto maximum=std::numeric_limits<std::uint64_t>::max();
    HistoryStepSchedule near_wrap(maximum-5,10,1);
    assert(near_wrap.next(maximum)==Decision::step);
    assert(near_wrap.next(0)==Decision::clock_error);
}

static void task_deadline_test() {
    HistoryReadTask task(fixture(),scope);
    HistoryStepSchedule schedule(0,12,5);
    unsigned steps=0;
    for (std::uint64_t now=0;now<=12;++now) {
        const auto decision=schedule.next(now);
        if (decision==Decision::step) {
            assert(task.step());
            ++steps;
        } else if (decision==Decision::expired) {
            assert(task.cancel());
        } else {
            assert(decision==Decision::wait);
        }
    }
    const auto result=task.result();
    assert(steps==3 && result.inspection.read.bytes_read==768);
    assert(result.state==HistoryTaskState::cancelled && result.close_ok);
    assert(!complete_history_inspection(result.inspection));
    assert(!task.step() && schedule.next(13)==Decision::expired);
}

static void task_completion_test() {
    HistoryReadTask task(fixture(),scope);
    HistoryStepSchedule schedule(0,100,5);
    unsigned steps=0;
    for (std::uint64_t now=0;now<100 && task.active();++now) {
        const auto decision=schedule.next(now);
        if (decision==Decision::step) {
            ++steps;
            if (!task.step()) schedule.finish();
        } else assert(decision==Decision::wait);
    }
    assert(steps==7 && task.result().state==HistoryTaskState::completed);
    assert(task.result().close_ok);
    assert(schedule.next(35)==Decision::finished);
}

int main() {
    timing_tests();
    terminal_tests();
    task_deadline_test();
    task_completion_test();
    std::puts("History step schedule: PASS (timing, deadline, rollback and task fixtures)");
}
