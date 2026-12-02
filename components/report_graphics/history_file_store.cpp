#include "history_file_store.hpp"
#include <limits>
#include <sys/stat.h>
#include <unistd.h>

namespace powerwatch::graphics {
namespace {
// Keep offsets representable even with 32-bit target off_t.
bool bounded(std::uint64_t offset) {
    return offset<=static_cast<std::uint64_t>(std::numeric_limits<off_t>::max());
}
}

bool HistoryFileStore::size(std::uint64_t& out) {
    out=0;
    struct stat st{};
    if (fd_<0 || fstat(fd_,&st)!=0 || !S_ISREG(st.st_mode) || st.st_size<0)
        return false;
    out=static_cast<std::uint64_t>(st.st_size);
    return true;
}

bool HistoryFileStore::read(std::uint64_t offset,MinuteBytes& out) {
    out={};
    std::uint64_t length=0;
    if (!size(length) || offset>length || length-offset<out.size() ||
        !bounded(offset) || !bounded(offset+out.size())) return false;
    const auto position=static_cast<off_t>(offset);
    if (lseek(fd_,position,SEEK_SET)!=position ||
        ::read(fd_,out.data(),out.size())!=static_cast<ssize_t>(out.size())) {
        out={};
        return false;
    }
    return true;
}

bool HistoryFileStore::append(const MinuteBytes& bytes) {
    std::uint64_t length=0;
    if (!size(length) || !bounded(length) ||
        static_cast<std::uint64_t>(std::numeric_limits<off_t>::max())-length<bytes.size())
        return false;
    return lseek(fd_,0,SEEK_END)==static_cast<off_t>(length) &&
        ::write(fd_,bytes.data(),bytes.size())==static_cast<ssize_t>(bytes.size());
}

bool HistoryFileStore::flush() {
    std::uint64_t length=0;
    return size(length) && fsync(fd_)==0;
}
}
