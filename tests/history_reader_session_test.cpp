#include "history_reader.hpp"
#include <cassert>
#include <memory>
#include <type_traits>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};
struct CloseFile {
    void operator()(std::FILE* file) const { std::fclose(file); }
};
using File=std::unique_ptr<std::FILE,CloseFile>;

static File fixture(bool bad=false) {
    File file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord row{};
    assert(encode_history_header(scope,header));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    for (std::uint64_t i=1;i<=64;++i) {
        assert(encode_history_record({i,{2300,0,0},3},row));
        if (bad && i==30) row[4]^=1;
        assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    }
    std::rewind(file.get());
    return file;
}

static void check_steps(std::size_t extent,bool bad) {
    auto file=fixture(bad);
    HistoryReadSession session(file.get(),scope,extent);
    assert(session.active());
    std::size_t steps=0,previous=0;
    while (session.active()) {
        const bool more=session.step();
        const auto result=session.result();
        assert(more==session.active());
        assert(result.bytes_read>=previous);
        assert(result.bytes_read-previous<=256);
        previous=result.bytes_read;
        ++steps;
        assert(steps<=extent/256+1);
        if (more) assert(result.state==HistoryReadState::invalid_input);
    }
    const auto result=session.result();
    const auto position=std::ftell(file.get());
    assert(!session.step());
    assert(std::ftell(file.get())==position);
    std::rewind(file.get());
    const auto sync=inspect_history_file(file.get(),scope,extent);
    assert(result.state==sync.state);
    assert(result.bytes_read==sync.bytes_read);
    assert(result.inspection.header==sync.inspection.header);
    assert(result.inspection.valid_bytes==sync.inspection.valid_bytes);
    assert(result.inspection.records.records==sync.inspection.records.records);
    assert(result.inspection.records.tail==sync.inspection.records.tail);
    if (bad) {
        assert(result.state==HistoryReadState::rejected);
        assert(result.inspection.records.records==29);
        assert(result.inspection.records.tail==HistoryTail::invalid);
    } else if (extent>1560) {
        assert(result.state==HistoryReadState::early_eof);
        assert(result.bytes_read==1560);
    } else {
        assert(result.state==HistoryReadState::extent_complete);
        assert(result.bytes_read==extent);
        assert(result.inspection.valid_bytes==extent/24*24);
    }
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryReadSession>::value);
    static_assert(sizeof(HistoryReadSession)<=320,"host session budget");
    for (auto extent:{24U,255U,256U,257U,768U,1559U,1560U,1561U})
        check_steps(extent,false);
    check_steps(1560,true);
    auto file=fixture();
    HistoryReadSession invalid(file.get(),scope,history_reader_max_extent+1);
    assert(!invalid.active() && !invalid.step());
    assert(std::ftell(file.get())==0);
    HistoryReadSession missing(nullptr,scope,24);
    assert(!missing.active() && !missing.step());
    std::printf("History read session: PASS, host state %zu bytes\n",
                sizeof(HistoryReadSession));
}
