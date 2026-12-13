// Compile-only probe. This translation unit is never linked into firmware.
#include "history_read_coordinator.hpp"
#include <type_traits>

using namespace powerwatch;

static_assert(!std::is_copy_constructible<HistoryReadCoordinator>::value);
static_assert(sizeof(HistoryReadCoordinator)<=192,"coordinator object budget");
static_assert(sizeof(SizedHistoryInspection)<=128,"inspection result budget");
static_assert(sizeof(HistoryReadSession)<=320,"read session object budget");

bool history_target_compile_probe(std::FILE* file,const HistoryScope& scope,
                                  SizedHistoryInspection& result) {
    HistoryReadCoordinator coordinator;
    if (!coordinator.enable(scope)) return false;
    return coordinator.inspect(file,result)==ReadCoordination::completed
        && complete_history_inspection(result);
}
