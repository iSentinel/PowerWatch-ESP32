#include "history_writer.hpp"
#include <cassert>
#include <cstdio>
#include <unistd.h>
#include <sys/stat.h>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
struct FileStore {
    int fd;
    bool size(std::uint64_t& out) {
        struct stat st{};
        if (fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size<0) return false;
        out=static_cast<std::uint64_t>(st.st_size);
        return true;
    }
    bool read(std::uint64_t offset,MinuteBytes& out) {
        return pread(fd,out.data(),out.size(),static_cast<off_t>(offset))==
            static_cast<ssize_t>(out.size());
    }
    bool append(const MinuteBytes& b) {
        return lseek(fd,0,SEEK_END)>=0 &&
            write(fd,b.data(),b.size())==static_cast<ssize_t>(b.size());
    }
    bool flush() { return fsync(fd)==0; }
};
MinuteRecord record(unsigned n) {
    MinuteRecord r{};
    r.meter=meter; r.boot=7; r.minute.start_ms=n*minute_ms;
    r.minute.points=1; r.minute.missing=1;
    return r;
}
}
int main() {
    // Anonymous temporary regular file: no persistent path or device.
    auto* file=std::tmpfile();
    assert(file);
    FileStore store{fileno(file)};
    {
        HistoryWriter<FileStore> writer(store,meter,7,5);
        assert(writer.load() && writer.append(record(0)) && writer.append(record(2)));
    }
    {
        HistoryWriter<FileStore> reader(store,meter,7,5);
        assert(reader.load() && reader.count()==2 && reader.append(record(3)));
    }
    MinuteBytes bytes{};
    assert(encode_minute(record(4),bytes));
    assert(lseek(store.fd,0,SEEK_END)==216);
    assert(write(store.fd,bytes.data(),17)==17 && store.flush());
    {
        HistoryWriter<FileStore> broken(store,meter,7,5);
        assert(!broken.load() && broken.locked() && !broken.append(record(4)));
    }
    std::uint64_t size=0;
    assert(store.size(size) && size==233);
    HistoryScanner scanner(meter,7,5);
    for (unsigned i=0;i<3;++i) {
        assert(store.read(i*72,bytes));
        assert(scanner.feed(bytes.data(),bytes.size()));
    }
    assert(pread(store.fd,bytes.data(),17,216)==17);
    assert(scanner.feed(bytes.data(),17));
    assert(scanner.finish()==HistoryScanStatus::partial_tail);
    assert(scanner.valid_bytes()==216 && scanner.count()==3);
    assert(fclose(file)==0);
    std::puts("History regular-file fixture: PASS (fsync, reload, partial tail preserved)");
}
