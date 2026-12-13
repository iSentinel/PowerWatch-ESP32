#pragma once
#include "history_record.hpp"

namespace powerwatch {

// Single-owner, bounded-memory inspection. No file access or repair.
// The caller establishes the journal's source/boot scope and byte limit.
class HistoryStream {
public:
    explicit HistoryStream(std::size_t limit):limit_(limit) {}

    bool feed(const std::uint8_t* data,std::size_t size) {
        if (finished_ || stopped_) return false;
        if ((!data && size) || size>limit_-received_) {
            stop(HistoryTail::invalid);
            return false;
        }
        received_+=size;
        for (std::size_t i=0;i<size;++i) {
            buffer_[used_++]=data[i];
            if (used_==buffer_.size() && !accept_record()) return false;
        }
        return true;
    }

    HistoryPrefix finish() {
        if (!finished_ && !stopped_ && used_)
            result_.tail=HistoryTail::partial;
        finished_=true;
        return result_;
    }

    std::size_t received() const { return received_; }
    std::size_t valid_bytes() const { return result_.records*buffer_.size(); }

private:
    void stop(HistoryTail reason) {
        stopped_=true;
        result_.tail=reason;
    }

    bool accept_record() {
        HistoryReading row{};
        if (!decode_history_record(buffer_,row)) {
            stop(HistoryTail::invalid);
            return false;
        }
        if (result_.records && row.observed_ms<=result_.last_ms) {
            stop(HistoryTail::out_of_order);
            return false;
        }
        ++result_.records;
        result_.last_ms=row.observed_ms;
        used_=0;
        return true;
    }

    HistoryRecord buffer_{};
    HistoryPrefix result_{};
    std::size_t limit_,received_=0,used_=0;
    bool finished_=false,stopped_=false;
};
}
