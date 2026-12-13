#include "history_csv.hpp"
#include <cassert>
#include <limits>
#include <string>

using namespace powerwatch;
using namespace powerwatch::management;

int main() {
    constexpr auto maximum=std::numeric_limits<std::uint64_t>::max();
    const HistoryScope scope{{192,168,254,254},maximum};
    VoltageHistory<> history;
    char out[history_csv_capacity]{};
    auto page=history_csv_page(history,scope,0,out,sizeof(out));
    assert(page.complete && !page.rows && page.bytes==sizeof(history_csv_header)-1);
    assert(!history_csv_page(history,scope,1,out,sizeof(out)).bytes && !out[0]);
    for (std::uint64_t i=0;i<130;++i) {
        const auto time=maximum-129+i;
        Observation sample{{{{400,true},{0,true},{0,false}}},time,true};
        assert(history.append(sample,time));
    }
    assert(history.size()==120);
    std::size_t offset=0;
    while (offset<history.size()) {
        page=history_csv_page(history,scope,offset,out,sizeof(out));
        assert(page.bytes && page.next>offset && page.rows<=16);
        assert(page.complete==(page.next==history.size()));
        const auto expected=std::string(out);
        assert(expected.size()==page.bytes);
        auto exact=history_csv_page(history,scope,offset,out,page.bytes+1);
        assert(exact.bytes==expected.size() && expected==out);
        assert(!history_csv_page(history,scope,offset,out,exact.bytes).bytes && !out[0]);
        std::fwrite(expected.data(),1,expected.size(),stdout);
        offset=page.next;
    }
    assert(!history_csv_page(history,{{},0},0,out,sizeof(out)).bytes && !out[0]);
    assert(!history_csv_page(history,scope,121,out,sizeof(out)).bytes && !out[0]);
    assert(!history_csv_page(history,scope,0,nullptr,0).bytes);
    assert(!history_csv_row(scope,{1,{0,1,0},1},out,sizeof(out)) && !out[0]);
    assert(!history_csv_row(scope,{1,{0,0,0},0},out,sizeof(out)) && !out[0]);
}
