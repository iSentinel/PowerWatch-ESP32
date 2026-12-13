#include "history_read_task.hpp"
#include <cassert>

#if defined(__GLIBC__)
#include <algorithm>
#include <cerrno>
#include <cstring>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};

struct Fixture {
    std::array<std::uint8_t,1560> data{};
    std::size_t position=0;
    unsigned reads=0,closes=0;

    Fixture() {
        HistoryHeader header{};
        HistoryRecord row{};
        assert(encode_history_header(scope,header));
        std::copy(header.begin(),header.end(),data.begin());
        for (std::uint64_t i=1;i<=64;++i) {
            assert(encode_history_record({i,{2300,0,0},3},row));
            std::copy(row.begin(),row.end(),data.begin()+24*i);
        }
    }

    static ssize_t read(void* cookie,char* out,std::size_t count) {
        auto& self=*static_cast<Fixture*>(cookie);
        const auto n=std::min(count,self.data.size()-self.position);
        std::memcpy(out,self.data.data()+self.position,n);
        self.position+=n;
        ++self.reads;
        return static_cast<ssize_t>(n);
    }

    static int seek(void* cookie,off64_t* offset,int whence) {
        auto& self=*static_cast<Fixture*>(cookie);
        off64_t base=0;
        if (whence==SEEK_CUR) base=static_cast<off64_t>(self.position);
        else if (whence==SEEK_END) base=static_cast<off64_t>(self.data.size());
        else if (whence!=SEEK_SET) return -1;
        if (*offset < -base || *offset > static_cast<off64_t>(self.data.size())-base)
            return -1;
        *offset+=base;
        self.position=static_cast<std::size_t>(*offset);
        return 0;
    }

    static int close(void* cookie) {
        auto& self=*static_cast<Fixture*>(cookie);
        ++self.closes;
        errno=EIO;
        return -1;
    }

    OwnedHistoryFile stream() {
        cookie_io_functions_t callbacks{};
        callbacks.read=read;
        callbacks.seek=seek;
        callbacks.close=close;
        OwnedHistoryFile file(fopencookie(this,"r",callbacks));
        assert(file);
        assert(std::setvbuf(file.get(),nullptr,_IONBF,0)==0);
        return file;
    }
};

static void close_after_read() {
    Fixture fixture;
    {
        HistoryReadTask task(fixture.stream(),scope);
        while (task.active()) task.step();
        const auto view=task.result();
        assert(complete_history_inspection(view.inspection));
        assert(view.state==HistoryTaskState::faulted && !view.close_ok);
        assert(fixture.closes==1);
        const auto reads=fixture.reads;
        assert(!task.step() && !task.cancel());
        assert(fixture.reads==reads);
    }
    assert(fixture.closes==1);
}

static void close_after_cancel() {
    for (unsigned count=0;count<7;++count) {
        Fixture fixture;
        {
            HistoryReadTask task(fixture.stream(),scope);
            for (unsigned i=0;i<count;++i) assert(task.step());
            const auto reads=fixture.reads;
            assert(task.cancel());
            const auto view=task.result();
            assert(view.state==HistoryTaskState::faulted && !view.close_ok);
            assert(view.inspection.read.state==HistoryReadState::cancelled);
            assert(!task.step() && !task.cancel());
            assert(fixture.reads==reads && fixture.closes==1);
        }
        assert(fixture.closes==1);
    }
}

int main() {
    close_after_read();
    close_after_cancel();
    Fixture invalid;
    {
        HistoryReadTask task(invalid.stream(),{{},0});
        assert(!task.active() && !task.result().close_ok);
        assert(task.result().state==HistoryTaskState::faulted);
    }
    assert(invalid.closes==1);
    Fixture abandoned;
    {
        HistoryReadTask task(abandoned.stream(),scope);
        assert(task.step());
    }
    assert(abandoned.closes==1);
    std::puts("History close error: PASS (10 injected EIO closures)");
}
#else
int main() {
    std::puts("History close error: SKIP (requires glibc)");
}
#endif
