#include "history_scan.hpp"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
using Status=HistoryScanStatus;
MinuteBytes record(std::uint64_t minute,std::uint64_t boot=7,IPv4 ip=meter) {
    MinuteRecord r{};
    r.meter=ip; r.boot=boot;
    r.minute.start_ms=minute*minute_ms;
    r.minute.points=1; r.minute.missing=1;
    MinuteBytes bytes{};
    assert(encode_minute(r,bytes));
    return bytes;
}
void append(std::vector<std::uint8_t>& out,const MinuteBytes& bytes) {
    out.insert(out.end(),bytes.begin(),bytes.end());
}
void prefixes() {
    std::vector<std::uint8_t> data;
    for (unsigned i=0;i<4;++i) append(data,record(i*2));
    for (std::size_t length=0;length<=data.size();++length) {
        for (std::size_t chunk:{1U,7U,72U,133U}) {
            HistoryScanner scanner(meter,7,4);
            for (std::size_t pos=0;pos<length;) {
                const auto take=std::min(chunk,length-pos);
                assert(scanner.feed(data.data()+pos,take));
                pos+=take;
            }
            const auto expected=length%72?Status::partial_tail:Status::clean;
            assert(scanner.finish()==expected && scanner.finish()==expected);
            assert(scanner.count()==length/72 && scanner.valid_bytes()==length/72*72);
            MinuteRecord last{};
            assert(scanner.last(last)==(length>=72));
            if (length>=72) assert(last.minute.start_ms==(length/72-1)*2*minute_ms);
            assert(!scanner.feed(data.data(),1));
        }
    }
}
void damage() {
    auto first=record(0);
    auto good=record(2);
    auto later=record(3);
    for (unsigned bit=0;bit<good.size()*8;++bit) {
        auto broken=good;
        broken[bit/8]^=static_cast<std::uint8_t>(1U<<(bit%8));
        std::vector<std::uint8_t> data;
        append(data,first); append(data,broken); append(data,later);
        HistoryScanner scanner(meter,7,3);
        assert(!scanner.feed(data.data(),data.size()));
        assert(scanner.finish()==Status::invalid_record);
        assert(scanner.count()==1 && scanner.valid_bytes()==72);
        assert(!scanner.feed(later.data(),later.size()));
    }
}
void semantics() {
    for (auto bad:{record(1),record(0),record(3,8),record(3,7,{192,168,1,24})}) {
        HistoryScanner scanner(meter,7,3);
        const auto first=record(1);
        assert(scanner.feed(first.data(),first.size()));
        assert(!scanner.feed(bad.data(),bad.size()));
        assert(scanner.finish()==Status::invalid_record && scanner.count()==1);
    }
    HistoryScanner capped(meter,7,1);
    const auto first=record(1);
    assert(capped.feed(first.data(),first.size()));
    assert(!capped.feed(first.data(),1));
    assert(capped.finish()==Status::limit && capped.count()==1);
    HistoryScanner exact(meter,7,1);
    assert(exact.feed(first.data(),first.size()) && exact.finish()==Status::clean);
    HistoryScanner bad(meter,0,1);
    assert(bad.finish()==Status::invalid_record);
    HistoryScanner null(meter,7,1);
    assert(null.feed(nullptr,0));
    assert(!null.feed(nullptr,1) && null.finish()==Status::invalid_record);
}
}
int main() {
    prefixes(); damage(); semantics();
    std::puts("History recovery scan: PASS (1156 truncation/chunk cases, 576 bit flips, scope/order/limit)");
}
