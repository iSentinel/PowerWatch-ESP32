#include "history_stream.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace powerwatch;

static std::array<std::uint8_t,72> fixture() {
    std::array<std::uint8_t,72> data{};
    HistoryRecord row{};
    for (std::size_t i=0;i<3;++i) {
        assert(encode_history_record({100+i,{2300,0,0},3},row));
        std::copy(row.begin(),row.end(),data.begin()+i*row.size());
    }
    return data;
}

static void fragment_tests() {
    const auto data=fixture();
    for (std::size_t end=0;end<=data.size();++end) {
        for (std::size_t chunk=1;chunk<=data.size();++chunk) {
            HistoryStream stream(data.size());
            for (std::size_t at=0;at<end;) {
                const auto n=std::min(chunk,end-at);
                assert(stream.feed(data.data()+at,n));
                at+=n;
            }
            const auto expected=inspect_history_prefix(data.data(),end);
            const auto actual=stream.finish();
            assert(actual.records==expected.records);
            assert(actual.last_ms==expected.last_ms);
            assert(actual.tail==expected.tail);
            assert(stream.valid_bytes()==expected.records*24);
            assert(stream.received()==end);
            assert(!stream.feed(data.data(),1));
            assert(stream.finish().tail==actual.tail);
        }
    }
}

static void fault_tests() {
    auto data=fixture();
    HistoryStream limit(48);
    assert(limit.feed(data.data(),24));
    assert(!limit.feed(data.data()+24,25));
    assert(limit.finish().tail==HistoryTail::invalid);
    assert(limit.valid_bytes()==24);
    HistoryStream null_input(72);
    assert(!null_input.feed(nullptr,1));
    assert(null_input.finish().tail==HistoryTail::invalid);
    HistoryStream empty(0);
    assert(empty.feed(nullptr,0));
    assert(empty.finish().tail==HistoryTail::clean);
    data[30]^=1;
    HistoryStream bad(72);
    assert(!bad.feed(data.data(),72));
    assert(!bad.feed(data.data(),24));
    assert(bad.finish().tail==HistoryTail::invalid && bad.valid_bytes()==24);
    data=fixture();
    std::copy_n(data.begin(),24,data.begin()+24);
    HistoryStream repeat(72);
    assert(!repeat.feed(data.data(),72));
    assert(repeat.finish().tail==HistoryTail::out_of_order);
    assert(repeat.valid_bytes()==24);
}

int main() {
    static_assert(sizeof(HistoryStream)<=128,"stream RAM budget");
    fragment_tests();
    fault_tests();
    std::printf("History stream: PASS (5256 fragmentation cases, %zu bytes)\n",
                sizeof(HistoryStream));
}
