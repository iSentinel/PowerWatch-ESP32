#pragma once
#include "minute_record.hpp"

namespace powerwatch::graphics {
enum class HistoryScanStatus { open, clean, partial_tail, invalid_record, limit };
// Read-only prefix scanner for one explicitly identified session.
// Stops on first invalid record; never searches for a new magic marker.
class HistoryScanner {
public:
    HistoryScanner(const IPv4& meter,std::uint64_t boot,std::uint32_t max_records);
    bool feed(const std::uint8_t* data,std::size_t size);
    HistoryScanStatus finish();
    HistoryScanStatus status() const { return status_; }
    std::uint32_t count() const { return count_; }
    std::uint64_t valid_bytes() const { return std::uint64_t{count_}*buffer_.size(); }
    bool last(MinuteRecord& out) const;
private:
    bool accept();
    IPv4 meter_{};
    std::uint64_t boot_=0;
    std::uint32_t limit_=0,count_=0;
    MinuteBytes buffer_{};
    std::size_t used_=0;
    MinuteRecord last_{};
    HistoryScanStatus status_=HistoryScanStatus::open;
};
}
