#include "history_read_service.hpp"
#include <cassert>
#include <type_traits>

using namespace powerwatch;
using State=HistoryServiceState;
using Reason=HistoryStepDecision;
static const HistoryScope scope{{192,168,1,10},42};

static OwnedHistoryFile fixture(bool partial=false) {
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
    if (partial) assert(std::fwrite(row.data(),1,7,file.get())==7);
    std::rewind(file.get());
    return file;
}

static void completed() {
    HistoryReadService service(fixture(),scope,0,100,5);
    for (std::uint64_t now=0;now<=30;++now) {
        service.tick(now);
        assert(service.result().steps==now/5+1);
    }
    const auto result=service.result();
    assert(result.state==State::completed && result.reason==Reason::finished);
    assert(result.task.close_ok && complete_history_inspection(result.task.inspection));
    assert(service.tick(31,true)==State::completed);
    assert(service.result().steps==7);
}

static void deadline() {
    HistoryReadService service(fixture(),scope,100,12,5);
    assert(service.tick(100)==State::running);
    for (unsigned i=0;i<100;++i) service.tick(100);
    assert(service.result().steps==1);
    assert(service.tick(105)==State::running);
    assert(service.tick(110)==State::running);
    assert(service.tick(112)==State::stopped);
    const auto result=service.result();
    assert(result.reason==Reason::expired && result.steps==3);
    assert(result.task.close_ok && result.task.inspection.read.bytes_read==768);
    assert(!complete_history_inspection(result.task.inspection));
    assert(service.tick(200,true)==State::stopped);
    assert(service.result().reason==Reason::expired && service.result().steps==3);
}

static void stop_conditions() {
    HistoryReadService cancel(fixture(),scope,10,100,5);
    assert(cancel.tick(10,true)==State::stopped);
    assert(cancel.result().reason==Reason::cancelled && cancel.result().steps==0);
    assert(cancel.result().task.close_ok);
    HistoryReadService clock(fixture(),scope,10,100,5);
    assert(clock.tick(20)==State::running);
    assert(clock.tick(19)==State::stopped);
    assert(clock.result().reason==Reason::clock_error && clock.result().steps==1);
    HistoryReadService invalid(fixture(),scope,10,0,5);
    assert(!invalid.active() && invalid.result().state==State::stopped);
    assert(invalid.result().reason==Reason::invalid && invalid.result().steps==0);
    assert(invalid.result().task.close_ok);
    HistoryReadService invalid_interval(fixture(),scope,10,100,0);
    assert(invalid_interval.result().reason==Reason::invalid);
    assert(!invalid_interval.active());
}

static void faults() {
    HistoryReadService missing({},scope,0,100,5);
    assert(!missing.active() && missing.result().state==State::faulted);
    assert(missing.tick(1)==State::faulted && missing.result().steps==0);
    HistoryReadService bad(fixture(true),scope,0,100,5);
    for (unsigned i=0;i<7;++i) bad.tick(i*5);
    assert(!bad.active() && bad.result().state==State::faulted);
    assert(bad.result().task.close_ok && bad.result().steps==7);
    assert(bad.tick(50)==State::faulted);
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryReadService>::value);
    static_assert(sizeof(HistoryReadService)<=768,"host service budget");
    completed();
    deadline();
    stop_conditions();
    faults();
    std::printf("History read service: PASS, host state %zu bytes\n",
                sizeof(HistoryReadService));
}
