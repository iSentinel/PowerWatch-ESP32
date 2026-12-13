// Isolated archive-only SDK probe; not linked into any firmware.
#include "history_sdk_task.hpp"

using namespace powerwatch;
static_assert(sizeof(HistorySdkTask)<=1024,"SDK task object budget");

bool history_sdk_compile_probe(OwnedHistoryFile file,const HistoryScope& scope,
                               HistoryDispatchResult& result,std::size_t& bytes) {
    HistorySdkTask task(std::move(file),scope,100,5);
    task.poll();
    task.poll(true);
    bool qualified=false;
    const bool observed=task.result(result,qualified);
    const bool stack=task.stack_high_water(bytes);
    return observed && stack && qualified;
}
