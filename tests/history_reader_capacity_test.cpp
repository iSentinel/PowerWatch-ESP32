#include "history_read_coordinator.hpp"
#include <cassert>
#include <chrono>
#include <memory>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};
constexpr auto limit=history_reader_max_extent;
constexpr auto records=limit/24-1;
constexpr auto clean_size=(records+1)*24;
static_assert(clean_size<=limit && limit-clean_size<24);
struct CloseFile {
    void operator()(std::FILE* file) const { std::fclose(file); }
};
using File=std::unique_ptr<std::FILE,CloseFile>;

static File fixture(std::size_t tail=0) {
    File file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord row{};
    assert(encode_history_header(scope,header));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    for (std::uint64_t i=1;i<=records;++i) {
        assert(encode_history_record({i,{2300,0,0},3},row));
        assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    }
    if (tail) assert(std::fwrite(row.data(),1,tail,file.get())==tail);
    std::rewind(file.get());
    return file;
}

static void capacity_test() {
    auto file=fixture();
    HistoryReadCoordinator coordinator;
    SizedHistoryInspection view{};
    assert(coordinator.enable(scope));
    const auto start=std::chrono::steady_clock::now();
    assert(coordinator.inspect(file.get(),view)==ReadCoordination::completed);
    const auto elapsed=std::chrono::duration<double,std::milli>(
        std::chrono::steady_clock::now()-start).count();
    assert(complete_history_inspection(view));
    assert(view.read.bytes_read==clean_size);
    assert(view.read.inspection.records.records==records);
    assert(view.read.inspection.records.last_ms==records);
    assert(std::ftell(file.get())==static_cast<long>(clean_size));
    assert(coordinator.disable());
    std::printf("History capacity: %zu bytes, %zu records, %.3f ms host\n",
                clean_size,records,elapsed);
}

static void tail_tests() {
    auto file=fixture(limit-clean_size);
    HistoryReadCoordinator coordinator;
    SizedHistoryInspection view{};
    assert(coordinator.enable(scope));
    assert(coordinator.inspect(file.get(),view)==ReadCoordination::completed);
    assert(view.extent==ExtentState::unchanged);
    assert(view.read.state==HistoryReadState::extent_complete);
    assert(view.read.bytes_read==limit);
    assert(view.read.inspection.records.tail==HistoryTail::partial);
    assert(view.read.inspection.valid_bytes==clean_size);
    std::rewind(file.get());
    assert(coordinator.inspect(file.get(),view)==ReadCoordination::unavailable);
    assert(std::ftell(file.get())==0);
    auto oversized=fixture(limit-clean_size+1);
    HistoryReadCoordinator second;
    assert(second.enable(scope));
    assert(second.inspect(oversized.get(),view)==ReadCoordination::completed);
    assert(view.extent==ExtentState::invalid);
    assert(view.read.bytes_read==0);
    assert(std::ftell(oversized.get())==0);
}

int main() {
    capacity_test();
    tail_tests();
    std::printf("History capacity: PASS; host coordinator %zu B, result %zu B\n",
                sizeof(HistoryReadCoordinator),sizeof(SizedHistoryInspection));
}
