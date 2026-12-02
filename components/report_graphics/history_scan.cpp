#include "history_scan.hpp"
#include <algorithm>

namespace powerwatch::graphics {
HistoryScanner::HistoryScanner(const IPv4& meter,std::uint64_t boot,
                               std::uint32_t max_records)
    : meter_(meter),boot_(boot),limit_(max_records) {
    if (!private_target(meter_) || !boot_ || !limit_)
        status_=HistoryScanStatus::invalid_record;
}
bool HistoryScanner::accept() {
    MinuteRecord record{};
    if (!decode_minute(buffer_,record) || record.meter!=meter_ ||
        record.boot!=boot_ || (count_ && record.minute.start_ms<=last_.minute.start_ms)) {
        status_=HistoryScanStatus::invalid_record;
        return false;
    }
    last_=record;
    ++count_;
    used_=0;
    return true;
}
bool HistoryScanner::feed(const std::uint8_t* data,std::size_t size) {
    if (status_!=HistoryScanStatus::open) return false;
    if (!data && size) {
        status_=HistoryScanStatus::invalid_record;
        return false;
    }
    while (size) {
        if (count_==limit_) {
            status_=HistoryScanStatus::limit;
            return false;
        }
        const auto take=std::min(size,buffer_.size()-used_);
        std::copy_n(data,take,buffer_.begin()+used_);
        used_+=take; data+=take; size-=take;
        if (used_==buffer_.size() && !accept()) return false;
    }
    return true;
}
HistoryScanStatus HistoryScanner::finish() {
    if (status_==HistoryScanStatus::open)
        status_=used_?HistoryScanStatus::partial_tail:HistoryScanStatus::clean;
    return status_;
}
bool HistoryScanner::last(MinuteRecord& out) const {
    out={};
    if (!count_) return false;
    out=last_;
    return true;
}
}
