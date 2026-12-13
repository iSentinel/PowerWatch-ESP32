#include "history_export_session.hpp"
#include <cassert>
#include <string>
#include <type_traits>

using namespace powerwatch;
using namespace powerwatch::management;
static const HistoryScope scope{{192,168,1,10},42};
static const PeerEvidence peer{1,2,3,true,true,true,true};

static void append(VoltageHistory<>& history,std::uint64_t time) {
    const Observation sample{{{{230,true},{0,true},{0,false}}},time,true};
    assert(history.append(sample,time));
}

static void sequential() {
    VoltageHistory<> history;
    for (std::uint64_t i=1;i<=120;++i) append(history,i);
    const HistoryExportSnapshot<> frozen(history,scope);
    HistoryExportSession<> session;
    assert(session.begin(history,scope,peer,100));
    char output[history_csv_capacity]{},expected[history_csv_capacity]{};
    for (std::size_t i=0;i<8;++i) {
        append(history,121+i);
        const auto ref=frozen.page(i*16,expected,sizeof(expected));
        const auto page=session.next(peer,100+i,output,sizeof(output));
        assert(ref.bytes==page.bytes && page.bytes>0);
        assert(std::string(expected)==output);
        assert(page.next==ref.next && page.complete==(i==7));
        assert(session.send_allowed(peer,100+i));
    }
    assert(session.send_allowed(peer,108));
    assert(!session.next(peer,109,output,sizeof(output)).bytes && !output[0]);
    assert(!session.send_allowed(peer,110));
    assert(!session.begin(history,scope,peer,111));
}

static void expiry_and_rollback() {
    VoltageHistory<> history;
    append(history,1);
    char output[history_csv_capacity]{};
    HistoryExportSession<> expired;
    assert(expired.begin(history,scope,peer,100));
    assert(expired.next(peer,5099,output,sizeof(output)).complete);
    assert(!expired.send_allowed(peer,5100));
    assert(!expired.send_allowed(peer,5099));
    HistoryExportSession<> rollback;
    assert(rollback.begin(history,scope,peer,100));
    assert(rollback.next(peer,101,output,sizeof(output)).bytes);
    assert(!rollback.send_allowed(peer,100));
    assert(!rollback.send_allowed(peer,102));
}

static void changed_peer() {
    VoltageHistory<> history;
    append(history,1);
    char output[history_csv_capacity]{};
    for (unsigned i=0;i<7;++i) {
        auto wrong=peer;
        switch (i) {
        case 0: ++wrong.connection; break;
        case 1: ++wrong.principal; break;
        case 2: ++wrong.policy_revision; break;
        case 3: wrong.enabled=false; break;
        case 4: wrong.local_peer=false; break;
        case 5: wrong.tls_verified=false; break;
        case 6: wrong.reader_role=false; break;
        }
        HistoryExportSession<> session;
        assert(session.begin(history,scope,peer,100));
        assert(!session.next(wrong,101,output,sizeof(output)).bytes);
        assert(!output[0] && !session.send_allowed(peer,102));
        HistoryExportSession<> after;
        assert(after.begin(history,scope,peer,100));
        assert(after.next(peer,101,output,sizeof(output)).bytes);
        assert(!after.send_allowed(wrong,102));
        assert(!after.send_allowed(peer,103));
    }
}

static void empty_and_failures() {
    VoltageHistory<> history;
    char output[history_csv_capacity]{};
    HistoryExportSession<> empty;
    assert(empty.begin(history,scope,peer,0));
    const auto page=empty.next(peer,0,output,sizeof(output));
    assert(page.bytes && page.complete && !page.rows);
    empty.close();
    assert(!empty.send_allowed(peer,0));
    HistoryExportSession<> short_buffer;
    assert(short_buffer.begin(history,scope,peer,0));
    assert(!short_buffer.next(peer,0,output,1).bytes && !output[0]);
    assert(!short_buffer.next(peer,0,output,sizeof(output)).bytes);
    HistoryExportSession<> invalid;
    assert(!invalid.begin(history,{{},0},peer,0));
    assert(!invalid.begin(history,scope,peer,0));
    HistoryExportSession<> denied;
    assert(!denied.begin(history,scope,{},0));
    HistoryExportSession<> premature;
    assert(premature.begin(history,scope,peer,0));
    assert(!premature.send_allowed(peer,0));
    assert(!premature.next(peer,0,output,sizeof(output)).bytes);
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryExportSession<>>::value);
    static_assert(sizeof(HistoryExportSession<>)<=2304,"export session budget");
    sequential();
    expiry_and_rollback();
    changed_peer();
    empty_and_failures();
    std::printf("History export session: PASS, host state %zu bytes\n",
                sizeof(HistoryExportSession<>));
}
