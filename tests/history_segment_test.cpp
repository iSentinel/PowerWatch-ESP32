#include "history_segment.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace powerwatch;

static const HistoryScope scope{{192,168,1,10},1234};

static std::array<std::uint8_t,96> fixture() {
    std::array<std::uint8_t,96> bytes{};
    HistoryHeader header{};
    assert(encode_history_header(scope,header));
    std::copy(header.begin(),header.end(),bytes.begin());
    HistoryRecord record{};
    for (std::size_t i=0;i<3;++i) {
        assert(encode_history_record({100+i,{2300,0,0},3},record));
        std::copy(record.begin(),record.end(),bytes.begin()+24*(i+1));
    }
    return bytes;
}

static void fragments() {
    const auto data=fixture();
    for (std::size_t end=0;end<=data.size();++end) {
        for (std::size_t chunk=1;chunk<=data.size();++chunk) {
            HistorySegment segment(scope,data.size());
            for (std::size_t at=0;at<end;) {
                const auto n=std::min(chunk,end-at);
                assert(segment.feed(data.data()+at,n));
                at+=n;
            }
            const auto result=segment.finish();
            if (end<24) {
                assert(result.header==SegmentHeaderState::incomplete);
                assert(result.valid_bytes==0 && result.records.records==0);
            } else {
                const auto expected=inspect_history_prefix(data.data()+24,end-24);
                assert(result.header==SegmentHeaderState::matched);
                assert(result.records.records==expected.records);
                assert(result.records.last_ms==expected.last_ms);
                assert(result.records.tail==expected.tail);
                assert(result.valid_bytes==24+expected.records*24);
            }
            assert(!segment.feed(data.data(),1));
            assert(segment.finish().valid_bytes==result.valid_bytes);
        }
    }
}

static void faults() {
    auto data=fixture();
    HistorySegment wrong({scope.meter,1235},data.size());
    assert(!wrong.feed(data.data(),data.size()));
    assert(wrong.finish().header==SegmentHeaderState::rejected);
    assert(wrong.finish().valid_bytes==0);
    HistorySegment too_small(scope,23);
    assert(!too_small.feed(data.data(),23));
    assert(too_small.finish().header==SegmentHeaderState::rejected);
    HistorySegment limit(scope,48);
    assert(limit.feed(data.data(),48));
    assert(!limit.feed(data.data()+48,1));
    assert(limit.finish().records.tail==HistoryTail::invalid);
    assert(limit.finish().valid_bytes==48);
    data[30]^=1;
    HistorySegment bad_record(scope,data.size());
    assert(!bad_record.feed(data.data(),data.size()));
    assert(bad_record.finish().header==SegmentHeaderState::matched);
    assert(bad_record.finish().valid_bytes==24);
    assert(bad_record.finish().records.tail==HistoryTail::invalid);
    data=fixture();
    data[0]^=1;
    HistorySegment bad_header(scope,data.size());
    assert(!bad_header.feed(data.data(),data.size()));
    assert(bad_header.finish().valid_bytes==0);
}

int main() {
    static_assert(sizeof(HistorySegment)<=192,"segment RAM budget");
    fragments();
    faults();
    std::printf("History segment: PASS (9312 fragment cases, %zu bytes)\n",
                sizeof(HistorySegment));
}
