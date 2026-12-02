#include "history_writer.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>

using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 meter{192,168,1,23};
MinuteRecord record(std::uint64_t minute) {
    MinuteRecord r{};
    r.meter=meter; r.boot=7; r.minute.start_ms=minute*minute_ms;
    r.minute.points=1; r.minute.missing=1;
    return r;
}
enum class Fault { none,size,read,write,short_write,flush,corrupt,extra };
struct Store {
    std::vector<std::uint8_t> data;
    Fault fault=Fault::none;
    unsigned writes=0,flushes=0;
    bool size(std::uint64_t& out) {
        out=data.size(); return fault!=Fault::size;
    }
    bool read(std::uint64_t pos,MinuteBytes& out) {
        if (fault==Fault::read || pos>data.size() || data.size()-pos<out.size())
            return false;
        std::copy_n(data.begin()+pos,out.size(),out.begin());
        return true;
    }
    bool append(const MinuteBytes& b) {
        ++writes;
        if (fault==Fault::write) return false;
        const auto n=fault==Fault::short_write?17:b.size();
        data.insert(data.end(),b.begin(),b.begin()+n);
        if (fault==Fault::corrupt) data.back()^=1;
        if (fault==Fault::extra) data.push_back(0);
        return true;
    }
    bool flush() { ++flushes; return fault!=Fault::flush; }
};
void normal() {
    Store store;
    HistoryWriter<Store> w(store,meter,7,3);
    assert(!w.append(record(0)) && w.load() && !w.load());
    assert(w.append(record(0)) && w.append(record(2)));
    assert(store.writes==2 && store.flushes==2 && w.count()==2);
    assert(!w.append(record(2)) && !w.append(record(1)));
    auto wrong=record(3); wrong.boot=8;
    assert(!w.append(wrong) && !w.locked());
    HistoryWriter<Store> resumed(store,meter,7,3);
    assert(resumed.load() && resumed.count()==2);
    assert(resumed.append(record(3)) && !resumed.append(record(4)));
    assert(store.data.size()==216 && store.writes==3);
}
void failures() {
    for (auto fault:{Fault::size,Fault::read,Fault::write,Fault::short_write,
                    Fault::flush,Fault::corrupt,Fault::extra}) {
        Store store;
        HistoryWriter<Store> w(store,meter,7,3);
        assert(w.load() && w.append(record(0)));
        store.fault=fault;
        assert(!w.append(record(1)) && w.locked() && w.count()==1);
        auto writes=store.writes;
        store.fault=Fault::none;
        assert(!w.append(record(1)) && !w.load() && store.writes==writes);
    }
}
void invalid_prefix() {
    Store store;
    HistoryWriter<Store> w(store,meter,7,3);
    assert(w.load() && w.append(record(0)));
    store.data.push_back(0);
    HistoryWriter<Store> partial(store,meter,7,3);
    assert(!partial.load() && partial.locked() && store.data.size()==73);
    store.data.pop_back();
    store.data[8]^=1;
    HistoryWriter<Store> corrupt(store,meter,7,3);
    assert(!corrupt.load() && corrupt.locked());
    assert(!w.append(record(1)) && w.locked() && store.writes==1);
    Store empty;
    HistoryWriter<Store> invalid(empty,meter,0,3);
    assert(!invalid.load() && invalid.locked());
}
}
int main() {
    normal(); failures(); invalid_prefix();
    std::puts("History writer mock QA: PASS (resume, seven faults, scope, limit, no retry)");
}
