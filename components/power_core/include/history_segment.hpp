#pragma once
#include "history_header.hpp"
#include "history_stream.hpp"

namespace powerwatch {

enum class SegmentHeaderState { incomplete, matched, rejected };
struct SegmentInspection {
    SegmentHeaderState header=SegmentHeaderState::incomplete;
    HistoryPrefix records{};
    std::size_t valid_bytes=0;
};

// Single-owner memory-only scanner. A trusted expected scope must be
// supplied by the caller; no file mutation or source authentication.
class HistorySegment {
public:
    HistorySegment(const HistoryScope& expected,std::size_t limit):
        expected_(expected),limit_(limit),
        records_(limit>=24?limit-24:0) {
        if (!valid_history_scope(expected_) || limit_<24) reject();
    }

    bool feed(const std::uint8_t* data,std::size_t size) {
        if (finished_ || stopped_) return false;
        if ((!data && size) || size>limit_-received_) {
            if (state_==SegmentHeaderState::matched) {
                records_.feed(nullptr,1);
                stopped_=true;
            } else reject();
            return false;
        }
        received_+=size;
        while (size && used_<header_.size()) {
            header_[used_++]=*data++;
            --size;
            if (used_==header_.size()) {
                if (!history_header_matches(header_,expected_)) {
                    reject();
                    return false;
                }
                state_=SegmentHeaderState::matched;
            }
        }
        if (size && !records_.feed(data,size)) {
            stopped_=true;
            return false;
        }
        return true;
    }

    SegmentInspection finish() {
        finished_=true;
        if (state_!=SegmentHeaderState::matched)
            return {state_,{},0};
        const auto prefix=records_.finish();
        return {state_,prefix,header_.size()+records_.valid_bytes()};
    }

private:
    void reject() {
        state_=SegmentHeaderState::rejected;
        stopped_=true;
    }

    HistoryScope expected_{};
    std::size_t limit_,received_=0,used_=0;
    HistoryHeader header_{};
    HistoryStream records_;
    SegmentHeaderState state_=SegmentHeaderState::incomplete;
    bool stopped_=false,finished_=false;
};
}
