#pragma once
#include "history_scan.hpp"

namespace powerwatch::graphics {
// Store contract: exclusive, synchronous, exact size/read/append and flush.
// An ambiguous I/O failure locks this owner. Readback is not power-loss proof.
template<class Store>
class HistoryWriter {
public:
    HistoryWriter(Store& store,const IPv4& meter,std::uint64_t boot,
                  std::uint32_t limit)
        : store_(store),meter_(meter),boot_(boot),limit_(limit) {}
    HistoryWriter(const HistoryWriter&)=delete;
    HistoryWriter& operator=(const HistoryWriter&)=delete;

    bool load() {
        if (loaded_ || locked_) return false;
        HistoryScanner scan(meter_,boot_,limit_);
        std::uint64_t size=0;
        if (!store_.size(size) || size%72 || size/72>limit_) return lock();
        MinuteBytes bytes{};
        for (std::uint64_t offset=0;offset<size;offset+=bytes.size())
            if (!store_.read(offset,bytes) || !scan.feed(bytes.data(),bytes.size()))
                return lock();
        if (scan.finish()!=HistoryScanStatus::clean || !same_size(size)) return lock();
        count_=scan.count();
        if (count_ && (!scan.last(last_) || !encode_minute(last_,last_bytes_)))
            return lock();
        loaded_=true;
        return true;
    }

    bool append(const MinuteRecord& r) {
        if (!loaded_ || locked_ || count_==limit_ || r.meter!=meter_ ||
            r.boot!=boot_ || (count_ && r.minute.start_ms<=last_.minute.start_ms))
            return false;
        MinuteBytes bytes{}, observed{};
        if (!encode_minute(r,bytes)) return false;
        const auto offset=std::uint64_t{count_}*bytes.size();
        if (!same_size(offset)) return lock();
        if (count_ && (!store_.read(offset-bytes.size(),observed) ||
                       observed!=last_bytes_)) return lock();
        if (!store_.append(bytes) || !store_.flush() ||
            !same_size(offset+bytes.size()) ||
            !store_.read(offset,observed) || observed!=bytes) return lock();
        last_=r; last_bytes_=bytes; ++count_;
        return true;
    }

    bool locked() const { return locked_; }
    std::uint32_t count() const { return count_; }
private:
    bool lock() { locked_=true; return false; }
    bool same_size(std::uint64_t expected) {
        std::uint64_t actual=0;
        return store_.size(actual) && actual==expected;
    }
    Store& store_;
    IPv4 meter_{};
    std::uint64_t boot_=0;
    std::uint32_t limit_=0,count_=0;
    MinuteRecord last_{};
    MinuteBytes last_bytes_{};
    bool loaded_=false,locked_=false;
};
}
