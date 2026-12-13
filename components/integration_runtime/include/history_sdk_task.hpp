#pragma once
#include "history_task_adapter.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace powerwatch {

// Owner-task-only adapter. No creation, deletion, publication or storage
// acquisition. Construct and destroy in the same live task; no ISR calls.
class HistorySdkTask {
public:
    HistorySdkTask(OwnedHistoryFile file,const HistoryScope& scope,
                   std::uint64_t budget_ms,std::uint64_t interval_ms):
        HistorySdkTask(std::move(file),scope,budget_ms,interval_ms,capture()) {}

    HistorySdkTask(const HistorySdkTask&)=delete;
    HistorySdkTask& operator=(const HistorySdkTask&)=delete;

    HistoryOwnerPoll poll(bool cancel=false) {
        const auto caller=current();
        if (!owner_ || caller!=owner_) return HistoryOwnerPoll::foreign;
        if (initial_us_<0) return HistoryOwnerPoll::invalid_clock;
        auto clock=[&]() -> std::int64_t {
            const auto us=esp_timer_get_time();
            return us<initial_us_?-1:us;
        };
        return adapter_.poll(caller,clock,cancel);
    }

    bool result(HistoryDispatchResult& out,bool& qualified) const {
        if (!adapter_.result(current(),out,qualified)) return false;
        if (initial_us_<0) {
            out.timing=HistoryTiming::clock_error;
            qualified=false;
        }
        return true;
    }

    bool stack_high_water(std::size_t& bytes) const {
        bytes=0;
        if (!owner_ || current()!=owner_) return false;
        bytes=static_cast<std::size_t>(uxTaskGetStackHighWaterMark(nullptr));
        return true;
    }

private:
    struct Context {
        std::uintptr_t owner;
        std::int64_t us;
    };

    static std::uintptr_t current() {
        return reinterpret_cast<std::uintptr_t>(xTaskGetCurrentTaskHandle());
    }

    static Context capture() {
        const auto owner=current();
        return {owner,owner?esp_timer_get_time():-1};
    }

    HistorySdkTask(OwnedHistoryFile file,const HistoryScope& scope,
                   std::uint64_t budget,std::uint64_t interval,Context context):
        owner_(context.owner),initial_us_(context.us),
        adapter_(std::move(file),scope,owner_,
                 context.us<0?0:static_cast<std::uint64_t>(context.us)/1000,
                 context.us<0?0:budget,interval) {}

    std::uintptr_t owner_;
    std::int64_t initial_us_;
    HistoryTaskAdapter adapter_;
};

}
