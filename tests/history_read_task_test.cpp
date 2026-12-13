#include "history_read_task.hpp"
#include <cassert>
#include <type_traits>
#if defined(__unix__)
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

using namespace powerwatch;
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

static int descriptor(const OwnedHistoryFile& file) {
#if defined(__unix__)
    return fileno(file.get());
#else
    (void)file;
    return -1;
#endif
}

static void closed(int fd) {
#if defined(__unix__)
    errno=0;
    assert(fcntl(fd,F_GETFD)==-1 && errno==EBADF);
#else
    (void)fd;
#endif
}

static void completed() {
    auto file=fixture();
    const auto fd=descriptor(file);
    HistoryReadTask task(std::move(file),scope);
    assert(!file && task.active());
    assert(task.result().inspection.read.state==HistoryReadState::in_progress);
    unsigned steps=0;
    while (task.active()) {
        task.step();
        assert(++steps<=7);
    }
    assert(steps==7);
    const auto view=task.result();
    assert(view.state==HistoryTaskState::completed && view.close_ok);
    assert(complete_history_inspection(view.inspection));
    closed(fd);
    assert(!task.step() && !task.cancel());
}

static void cancelled() {
    for (unsigned count=0;count<7;++count) {
        auto file=fixture();
        const auto fd=descriptor(file);
        HistoryReadTask task(std::move(file),scope);
        for (unsigned i=0;i<count;++i) assert(task.step());
        assert(task.cancel() && !task.active());
        const auto view=task.result();
        assert(view.state==HistoryTaskState::cancelled && view.close_ok);
        assert(view.inspection.read.state==HistoryReadState::cancelled);
        assert(view.inspection.read.bytes_read==count*256);
        assert(!complete_history_inspection(view.inspection));
        closed(fd);
        assert(!task.step() && !task.cancel());
    }
}

static void failures() {
    auto file=fixture(true);
    const auto fd=descriptor(file);
    HistoryReadTask task(std::move(file),scope);
    while (task.active()) task.step();
    assert(task.result().state==HistoryTaskState::faulted);
    assert(task.result().close_ok);
    closed(fd);
    auto wrong=fixture();
    const auto wrong_fd=descriptor(wrong);
    HistoryReadTask invalid(std::move(wrong),{{},0});
    assert(!invalid.active() && invalid.result().close_ok);
    assert(invalid.result().state==HistoryTaskState::faulted);
    closed(wrong_fd);
    HistoryReadTask missing({},scope);
    assert(!missing.active() && !missing.result().close_ok);
    assert(missing.result().state==HistoryTaskState::faulted);
}

static void abandoned() {
    auto file=fixture();
    const auto fd=descriptor(file);
    {
        HistoryReadTask task(std::move(file),scope);
        assert(task.step());
    }
    closed(fd);
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryReadTask>::value);
    static_assert(sizeof(HistoryReadTask)<=640,"host task object budget");
    completed();
    cancelled();
    failures();
    abandoned();
    std::printf("History read task: PASS, host state %zu bytes\n",
                sizeof(HistoryReadTask));
}
