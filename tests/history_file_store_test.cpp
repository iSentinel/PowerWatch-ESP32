#include "history_file_store.hpp"
#include "history_writer.hpp"
#include <cassert>
#include <cstdio>
#include <fcntl.h>
#include <limits>
#include <unistd.h>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
MinuteRecord record(unsigned n) {
    MinuteRecord r{};
    r.meter=meter; r.boot=7; r.minute.start_ms=n*minute_ms;
    r.minute.points=1; r.minute.missing=1;
    return r;
}
void regular_file() {
    auto* file=std::tmpfile();
    assert(file);
    const int fd=fileno(file);
    HistoryFileStore store(fd);
    HistoryWriter<HistoryFileStore> writer(store,meter,7,5);
    assert(writer.load() && writer.append(record(0)) && writer.append(record(2)));
    std::uint64_t size=0;
    assert(store.size(size) && size==144);
    MinuteBytes b{};
    assert(store.read(72,b));
    MinuteRecord decoded{};
    assert(decode_minute(b,decoded) && decoded.minute.start_ms==120000);
    assert(!store.read(73,b) && b==MinuteBytes{});
    assert(!store.read(std::numeric_limits<std::uint64_t>::max(),b));
    assert(store.size(size) && size==144);
    HistoryWriter<HistoryFileStore> resumed(store,meter,7,5);
    assert(resumed.load() && resumed.count()==2 && resumed.append(record(3)));
    assert(fclose(file)==0);
}
void rejection() {
    HistoryFileStore invalid(-1);
    MinuteBytes b{};
    std::uint64_t length=9;
    assert(!invalid.size(length) && length==0);
    assert(!invalid.read(0,b) && !invalid.append(b) && !invalid.flush());
    int pipefd[2]{};
    assert(pipe(pipefd)==0);
    HistoryFileStore pipe_store(pipefd[0]);
    assert(!pipe_store.size(length) && !pipe_store.append(b));
    assert(close(pipefd[0])==0 && close(pipefd[1])==0);
    const auto dir=open(".",O_RDONLY|O_DIRECTORY);
    assert(dir>=0);
    HistoryFileStore directory(dir);
    assert(!directory.size(length) && !directory.read(0,b));
    assert(close(dir)==0);
}
}
int main() {
    regular_file(); rejection();
    std::puts("History file store: PASS (regular descriptor, bounds, append, flush, invalid file type)");
}
