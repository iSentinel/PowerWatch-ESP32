#include "history_export_snapshot.hpp"
#include <cassert>
#include <string>
#include <type_traits>

using namespace powerwatch;
using namespace powerwatch::management;

static const HistoryScope initial_scope{{192,168,1,10},42};

static void append(VoltageHistory<>& history,std::uint64_t time) {
    const Observation sample{{{{230,true},{0,true},{0,false}}},time,true};
    assert(history.append(sample,time));
}

static void frozen_pages() {
    VoltageHistory<> history;
    for (std::uint64_t t=1;t<=130;++t) append(history,t);
    auto scope=initial_scope;
    const HistoryExportSnapshot<> snapshot(history,scope);
    assert(snapshot.valid() && snapshot.size()==120);
    char expected[history_csv_capacity]{},actual[history_csv_capacity]{};
    std::array<std::string,8> pages{};
    for (std::size_t i=0;i<pages.size();++i) {
        const auto p=history_csv_page(history,scope,i*16,expected,sizeof(expected));
        assert(p.bytes);
        pages[i]=expected;
    }
    scope={{10,1,2,3},43};
    for (std::size_t i=0;i<pages.size();++i) {
        for (std::uint64_t t=131+i*120;t<251+i*120;++t) append(history,t);
        const auto p=snapshot.page(i*16,actual,sizeof(actual));
        assert(p.bytes==pages[i].size() && pages[i]==actual);
        assert(p.next==std::min((i+1)*16UL,120UL));
        assert(p.complete==(i==7));
    }
    const HistoryExportSnapshot<> current(history,scope);
    assert(current.page(0,actual,sizeof(actual)).bytes);
    assert(pages[0]!=actual);
    assert(snapshot.page(0,actual,sizeof(actual)).bytes && pages[0]==actual);
}

static void empty_and_invalid() {
    VoltageHistory<> history;
    const HistoryExportSnapshot<> empty(history,initial_scope);
    append(history,1);
    char out[history_csv_capacity]{};
    auto page=empty.page(0,out,sizeof(out));
    assert(page.bytes && page.complete && !page.rows && !page.next);
    assert(empty.size()==0);
    assert(!empty.page(1,out,sizeof(out)).bytes && !out[0]);
    const HistoryExportSnapshot<> invalid(history,{{},0});
    assert(!invalid.valid() && !invalid.size());
    assert(!invalid.page(0,out,sizeof(out)).bytes && !out[0]);
    const HistoryExportSnapshot<> valid(history,initial_scope);
    assert(valid.page(0,out,sizeof(out)).bytes);
    assert(!valid.page(0,out,1).bytes && !out[0]);
    assert(!valid.page(0,nullptr,0).bytes);
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryExportSnapshot<>>::value);
    static_assert(sizeof(HistoryExportSnapshot<>)<=2176,"snapshot object budget");
    frozen_pages();
    empty_and_invalid();
    std::printf("History export snapshot: PASS, host state %zu bytes\n",
                sizeof(HistoryExportSnapshot<>));
}
