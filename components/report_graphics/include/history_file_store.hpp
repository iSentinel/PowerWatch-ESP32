#pragma once
#include "minute_record.hpp"

namespace powerwatch::graphics {
// Borrowed descriptor of an already opened regular file, exclusively
// owned by the caller during use. No open, close, mount or repair.
class HistoryFileStore {
public:
    explicit HistoryFileStore(int descriptor) : fd_(descriptor) {}
    HistoryFileStore(const HistoryFileStore&)=delete;
    HistoryFileStore& operator=(const HistoryFileStore&)=delete;
    bool size(std::uint64_t& out);
    bool read(std::uint64_t offset,MinuteBytes& out);
    bool append(const MinuteBytes& bytes);
    bool flush();
private:
    int fd_;
};
}
