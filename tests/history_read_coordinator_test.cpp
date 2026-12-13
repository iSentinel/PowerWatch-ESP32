#include "history_read_coordinator.hpp"
#include <atomic>
#include <cassert>
#include <memory>
#include <thread>
#include <vector>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};
struct CloseFile {
    void operator()(std::FILE* file) const { std::fclose(file); }
};
using File=std::unique_ptr<std::FILE,CloseFile>;

static File fixture(const HistoryScope& source) {
    File file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord row{};
    assert(encode_history_header(source,header));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    for (std::uint64_t i=1;i<=512;++i) {
        assert(encode_history_record({i,{2300,0,0},3},row));
        assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    }
    std::rewind(file.get());
    return file;
}

static void concurrent_read_tests() {
    HistoryReadCoordinator coordinator;
    assert(coordinator.enable(scope));
    constexpr unsigned workers=8;
    std::atomic<unsigned> ready{0},completed{0},busy{0};
    std::atomic<bool> go{false};
    std::vector<std::thread> threads;
    for (unsigned i=0;i<workers;++i) {
        threads.emplace_back([&] {
            auto file=fixture(scope);
            SizedHistoryInspection view{};
            ++ready;
            while (!go.load()) std::this_thread::yield();
            const auto result=coordinator.inspect(file.get(),view);
            if (result==ReadCoordination::busy) {
                ++busy;
                assert(std::ftell(file.get())==0);
                assert(view.read.bytes_read==0);
            } else {
                assert(result==ReadCoordination::completed);
                assert(complete_history_inspection(view));
                assert(view.read.inspection.records.records==512);
                ++completed;
            }
        });
    }
    while (ready.load()!=workers) std::this_thread::yield();
    go.store(true);
    for (auto& thread:threads) thread.join();
    assert(completed.load()>0);
    assert(completed.load()+busy.load()==workers);
    assert(coordinator.disable());
}

static void lifecycle_tests() {
    HistoryReadCoordinator coordinator;
    auto file=fixture(scope);
    SizedHistoryInspection view{};
    assert(coordinator.inspect(file.get(),view)==ReadCoordination::unavailable);
    assert(std::ftell(file.get())==0);
    assert(coordinator.enable(scope));
    assert(coordinator.inspect(file.get(),view)==ReadCoordination::completed);
    assert(complete_history_inspection(view));
    assert(coordinator.disable());
    assert(coordinator.enable({scope.meter,43}));
    std::rewind(file.get());
    assert(coordinator.inspect(file.get(),view)==ReadCoordination::completed);
    assert(view.read.state==HistoryReadState::rejected);
    std::rewind(file.get());
    assert(coordinator.inspect(file.get(),view)==ReadCoordination::unavailable);
    assert(std::ftell(file.get())==0);
    assert(!coordinator.disable());
}

int main() {
    lifecycle_tests();
    for (int i=0;i<20;++i) concurrent_read_tests();
    std::puts("History read coordinator: PASS (160 concurrent fixture calls)");
}
