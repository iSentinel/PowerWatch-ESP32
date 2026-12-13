#include "history_reader.hpp"
#include <cassert>
#include <memory>

using namespace powerwatch;

static const HistoryScope scope{{192,168,1,10},42};
struct CloseFile {
    void operator()(std::FILE* file) const { std::fclose(file); }
};
using File=std::unique_ptr<std::FILE,CloseFile>;

static File fixture(std::size_t tail=0) {
    File file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    assert(encode_history_header(scope,header));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    HistoryRecord row{};
    for (std::uint64_t i=1;i<=20;++i) {
        assert(encode_history_record({i,{2300,0,0},3},row));
        assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    }
    if (tail) assert(std::fwrite(row.data(),1,tail,file.get())==tail);
    std::rewind(file.get());
    return file;
}

static void extent_tests() {
    auto file=fixture();
    auto result=inspect_history_file(file.get(),scope,504);
    assert(result.state==HistoryReadState::extent_complete);
    assert(result.inspection.header==SegmentHeaderState::matched);
    assert(result.inspection.records.records==20);
    assert(result.inspection.records.tail==HistoryTail::clean);
    assert(result.bytes_read==504 && result.inspection.valid_bytes==504);
    std::rewind(file.get());
    result=inspect_history_file(file.get(),scope,48);
    assert(result.state==HistoryReadState::extent_complete);
    assert(result.inspection.records.records==1);
    assert(std::ftell(file.get())==48);
    std::rewind(file.get());
    result=inspect_history_file(file.get(),scope,505);
    assert(result.state==HistoryReadState::early_eof);
    assert(result.bytes_read==504);
    std::rewind(file.get());
    result=inspect_history_file(file.get(),scope,23);
    assert(result.state==HistoryReadState::invalid_input);
    assert(std::ftell(file.get())==0);
    result=inspect_history_file(file.get(),scope,history_reader_max_extent+1);
    assert(result.state==HistoryReadState::invalid_input);
    assert(std::ftell(file.get())==0);
}

static void fault_tests() {
    auto file=fixture(7);
    auto result=inspect_history_file(file.get(),scope,511);
    assert(result.state==HistoryReadState::extent_complete);
    assert(result.inspection.records.tail==HistoryTail::partial);
    assert(result.inspection.valid_bytes==504);
    std::rewind(file.get());
    result=inspect_history_file(file.get(),{scope.meter,43},511);
    assert(result.state==HistoryReadState::rejected);
    assert(result.inspection.valid_bytes==0);
    std::rewind(file.get());
    assert(std::fputc('X',file.get())=='X');
    std::rewind(file.get());
    result=inspect_history_file(file.get(),scope,511);
    assert(result.state==HistoryReadState::rejected);
    assert(result.inspection.valid_bytes==0);
    assert(inspect_history_file(nullptr,scope,24).state==HistoryReadState::invalid_input);
    std::rewind(file.get());
    result=inspect_history_file(file.get(),{{},0},24);
    assert(result.state==HistoryReadState::invalid_input);
    assert(std::ftell(file.get())==0);
}

int main() {
    extent_tests();
    fault_tests();
#if defined(__unix__)
    File unreadable(std::fopen("/dev/null","wb"));
    assert(unreadable);
    const auto failed=inspect_history_file(unreadable.get(),scope,24);
    assert(failed.state==HistoryReadState::io_error);
    assert(failed.inspection.valid_bytes==0);
#endif
    std::puts("History reader: PASS (bounded extent, early EOF, partial and rejected segment)");
}
