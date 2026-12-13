// Compile-only probe. This translation unit is never linked into firmware.
#include "history_read_coordinator.hpp"
#include "history_read_task.hpp"
#include "history_step_schedule.hpp"
#include "history_read_service.hpp"
#include "history_read_dispatch.hpp"
#include "history_task_adapter.hpp"
#include "history_csv.hpp"
#include "history_export_snapshot.hpp"
#include "history_export_session.hpp"
#include <type_traits>

using namespace powerwatch;

static_assert(!std::is_copy_constructible<HistoryReadCoordinator>::value);
static_assert(sizeof(HistoryReadCoordinator)<=192,"coordinator object budget");
static_assert(sizeof(SizedHistoryInspection)<=128,"inspection result budget");
static_assert(sizeof(HistoryReadSession)<=320,"read session object budget");
static_assert(sizeof(SizedHistoryReadSession)<=448,"sized session object budget");
static_assert(sizeof(HistoryReadTask)<=640,"owned task object budget");
static_assert(sizeof(HistoryStepSchedule)<=64,"step schedule object budget");
static_assert(sizeof(HistoryReadService)<=768,"read service object budget");
static_assert(sizeof(HistoryReadDispatch)<=896,"dispatch object budget");
static_assert(sizeof(HistoryTaskAdapter)<=960,"task adapter object budget");

bool history_target_compile_probe(std::FILE* file,const HistoryScope& scope,
                                  SizedHistoryInspection& result) {
    HistoryReadCoordinator coordinator;
    if (!coordinator.enable(scope)) return false;
    return coordinator.inspect(file,result)==ReadCoordination::completed
        && complete_history_inspection(result);
}

HistoryReadState history_cancel_compile_probe(std::FILE* file,
                                              const HistoryScope& scope) {
    SizedHistoryReadSession session(file,scope);
    if (session.step()) session.cancel();
    return session.result().read.state;
}

HistoryTaskState history_owned_compile_probe(OwnedHistoryFile file,
                                            const HistoryScope& scope) {
    HistoryReadTask task(std::move(file),scope);
    if (task.step()) task.cancel();
    return task.result().state;
}

HistoryStepDecision history_schedule_compile_probe(std::uint64_t start,
                                                  std::uint64_t now) {
    HistoryStepSchedule schedule(start,100,5);
    return schedule.next(now);
}

HistoryServiceState history_service_compile_probe(OwnedHistoryFile file,
    const HistoryScope& scope,std::uint64_t now) {
    HistoryReadService service(std::move(file),scope,now,100,5);
    service.tick(now);
    return service.tick(now,true);
}

bool history_dispatch_compile_probe(OwnedHistoryFile file,
    const HistoryScope& scope,std::uint64_t (*clock)()) {
    const auto start=clock();
    HistoryReadDispatch dispatch(std::move(file),scope,start,100,5);
    dispatch.poll(clock);
    return dispatch.result().qualified();
}

HistoryOwnerPoll history_adapter_compile_probe(OwnedHistoryFile file,
    const HistoryScope& scope,std::uintptr_t owner,std::uint64_t start,
    std::int64_t (*clock)()) {
    HistoryTaskAdapter adapter(std::move(file),scope,owner,start,100,5);
    return adapter.poll(owner,clock);
}

management::HistoryCsvPage history_csv_compile_probe(
    const VoltageHistory<>& history,const HistoryScope& scope,
    std::size_t offset,char* output,std::size_t capacity) {
    return management::history_csv_page(history,scope,offset,output,capacity);
}

static_assert(sizeof(management::HistoryExportSnapshot<>)<=2176,
              "export snapshot object budget");

management::HistoryCsvPage history_export_compile_probe(
    const VoltageHistory<>& history,const HistoryScope& scope,
    std::size_t offset,char* output,std::size_t capacity) {
    const management::HistoryExportSnapshot<> snapshot(history,scope);
    return snapshot.page(offset,output,capacity);
}

static_assert(sizeof(management::HistoryExportSession<>)<=2304,
              "export session object budget");

management::HistoryCsvPage history_export_session_compile_probe(
    const VoltageHistory<>& history,const HistoryScope& scope,
    management::PeerEvidence peer,std::uint64_t now,char* output,std::size_t cap) {
    management::HistoryExportSession<> session;
    if (!session.begin(history,scope,peer,now)) return {};
    return session.next(peer,now,output,cap);
}
