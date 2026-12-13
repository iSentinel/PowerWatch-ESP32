#include "history_record.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <algorithm>

using namespace powerwatch;

static void codec_test() {
    HistoryReading sample{std::numeric_limits<std::uint64_t>::max(),{2300,0,0},3};
    HistoryRecord bytes{};
    assert(encode_history_record(sample,bytes));
    HistoryReading row{};
    assert(decode_history_record(bytes,row));
    assert(row.observed_ms==sample.observed_ms && row.decivolts==sample.decivolts);
    assert(row.valid_mask==3);
    assert(bytes[12]==0xfc && bytes[13]==8);
    for (std::size_t i=0;i<bytes.size();++i) {
        for (unsigned bit=0;bit<8;++bit) {
            auto broken=bytes;
            broken[i]^=static_cast<std::uint8_t>(1U<<bit);
            assert(!decode_history_record(broken,row) && row.valid_mask==0);
        }
    }
    sample.valid_mask=1; sample.decivolts[1]=1;
    assert(!encode_history_record(sample,bytes));
    sample.valid_mask=7; sample.decivolts[1]=4001;
    assert(!encode_history_record(sample,bytes));
    sample.valid_mask=0;
    assert(!encode_history_record(sample,bytes));
}

static void prefix_test() {
    std::array<std::uint8_t,72> data{};
    HistoryRecord bytes{};
    for (std::size_t i=0;i<3;++i) {
        assert(encode_history_record({100+i,{2300,0,0},3},bytes));
        std::copy(bytes.begin(),bytes.end(),data.begin()+24*i);
    }
    assert(inspect_history_prefix(nullptr,0).tail==HistoryTail::clean);
    assert(inspect_history_prefix(nullptr,1).tail==HistoryTail::invalid);
    for (std::size_t size=0;size<=data.size();++size) {
        const auto result=inspect_history_prefix(data.data(),size);
        assert(result.records==size/24);
        assert(result.tail==(size%24?HistoryTail::partial:HistoryTail::clean));
        assert(result.last_ms==(size/24?99+size/24:0));
    }
    auto broken=data;
    broken[30]^=1;
    auto result=inspect_history_prefix(broken.data(),broken.size());
    assert(result.records==1 && result.tail==HistoryTail::invalid);
    std::copy(data.begin(),data.begin()+24,broken.begin()+24);
    result=inspect_history_prefix(broken.data(),broken.size());
    assert(result.records==1 && result.tail==HistoryTail::out_of_order);
}

int main() {
    codec_test();
    prefix_test();
    std::puts("History record: PASS (192 bit corruptions, 73 prefix lengths)");
}
