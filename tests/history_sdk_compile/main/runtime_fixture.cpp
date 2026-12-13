#include "runtime_fixture.hpp"
#include "history_sdk_task.hpp"
#include <algorithm>

namespace powerwatch::qa {
namespace {
constexpr HistoryScope scope{{192,168,1,10},42};
constexpr std::size_t rows=64;
constexpr std::uint64_t budget_ms=2000;
constexpr std::uint64_t interval_ms=10;
constexpr std::size_t max_polls=128;
using Bytes=std::array<std::uint8_t,(rows+1)*24>;

bool prepare(Bytes& bytes,HistoryFixtureCase scenario) {
    HistoryHeader header{};
    HistoryRecord record{};
    if (!encode_history_header(scope,header)) return false;
    std::copy(header.begin(),header.end(),bytes.begin());
    for (std::size_t i=1;i<=rows;++i) {
        if (!encode_history_record({i,{2300,0,0},3},record)) return false;
        std::copy(record.begin(),record.end(),bytes.begin()+i*24);
    }
    if (scenario==HistoryFixtureCase::corrupt) bytes[30*24+4]^=1;
    return true;
}

bool expected(HistoryFixtureCase scenario,const HistoryDispatchResult& view) {
    if (!view.service.task.close_ok || view.timing!=HistoryTiming::valid)
        return false;
    switch (scenario) {
    case HistoryFixtureCase::clean:
        return view.qualified() && view.service.steps==7 &&
            view.service.task.inspection.read.inspection.records.records==rows;
    case HistoryFixtureCase::cancel:
        return !view.qualified() && view.service.steps==2 &&
            view.service.reason==HistoryStepDecision::cancelled &&
            view.service.task.inspection.read.state==HistoryReadState::cancelled;
    case HistoryFixtureCase::corrupt:
        return !view.qualified() && view.service.state==HistoryServiceState::faulted &&
            view.service.task.inspection.read.state==HistoryReadState::rejected &&
            view.service.task.inspection.read.inspection.records.records==29;
    }
    return false;
}

bool drive(HistorySdkTask& task,HistoryFixtureCase scenario,
           HistoryFixtureResult& out) {
    HistoryDispatchResult view{};
    bool qualified=false;
    for (std::size_t i=0;i<max_polls;++i) {
        const bool cancel=scenario==HistoryFixtureCase::cancel && view.service.steps==2;
        const auto status=task.poll(cancel);
        ++out.polls;
        if (!task.result(view,qualified)) return false;
        if (status==HistoryOwnerPoll::terminal) {
            out.steps=view.service.steps;
            out.max_tick_ms=view.max_call_ms;
            return qualified==view.qualified() && expected(scenario,view) &&
                task.stack_high_water(out.stack_bytes);
        }
        if (status!=HistoryOwnerPoll::active) return false;
        const auto ticks=pdMS_TO_TICKS(interval_ms);
        vTaskDelay(ticks?ticks:1);
    }
    task.poll(true);
    return false;
}
}

HistoryFixtureResult run_history_memory_fixture(HistoryFixtureCase scenario) {
    HistoryFixtureResult out{};
    Bytes bytes{};
    if (!prepare(bytes,scenario)) return out;
    const auto start=esp_timer_get_time();
    if (start<0 || !xTaskGetCurrentTaskHandle()) return out;
    bool observed=false;
    {
        OwnedHistoryFile file(fmemopen(bytes.data(),bytes.size(),"rb"));
        if (!file) return out;
        HistorySdkTask task(std::move(file),scope,budget_ms,interval_ms);
        observed=drive(task,scenario,out);
    }
    const auto end=esp_timer_get_time();
    if (end<start) return out;
    out.elapsed_us=static_cast<std::uint64_t>(end-start);
    out.passed=observed && out.stack_bytes>=2048 &&
        out.max_tick_ms<=50 && out.elapsed_us<budget_ms*1000;
    return out;
}

}
