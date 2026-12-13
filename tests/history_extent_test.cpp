#include "history_extent.hpp"
#include <cassert>
#include <memory>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};
struct CloseFile {
    void operator()(std::FILE* file) const { std::fclose(file); }
};
using File=std::unique_ptr<std::FILE,CloseFile>;

static File fixture() {
    File file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord row{};
    assert(encode_history_header(scope,header));
    assert(encode_history_record({100,{2300,0,0},3},row));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    assert(std::fwrite(row.data(),1,row.size(),file.get())==row.size());
    std::rewind(file.get());
    return file;
}

static void inspect_tests() {
    auto file=fixture();
    const auto result=inspect_sized_history_file(file.get(),scope);
    assert(result.extent==ExtentState::unchanged);
    assert(result.before.bytes==48 && result.after.bytes==48);
    assert(result.read.state==HistoryReadState::extent_complete);
    assert(result.read.inspection.valid_bytes==48);
    assert(std::ftell(file.get())==48);
    assert(inspect_sized_history_file(file.get(),scope).extent==ExtentState::invalid);
    std::rewind(file.get());
    const auto wrong=inspect_sized_history_file(file.get(),{scope.meter,43});
    assert(wrong.extent==ExtentState::unchanged);
    assert(wrong.read.state==HistoryReadState::rejected);
    assert(wrong.read.inspection.valid_bytes==0);
}

static void extent_tests() {
    auto file=fixture();
    assert(std::fseek(file.get(),7,SEEK_SET)==0);
    const auto before=observe_history_extent(file.get());
    assert(before.available && before.bytes==48);
    assert(std::ftell(file.get())==7);
    assert(std::fseek(file.get(),0,SEEK_END)==0);
    assert(std::fputc(1,file.get())==1);
    assert(std::fflush(file.get())==0);
    const auto after=observe_history_extent(file.get());
    assert(after.available && after.bytes==49);
    assert(compare_history_extents(before,after)==ExtentState::changed);
    std::rewind(file.get());
    const auto partial=inspect_sized_history_file(file.get(),scope);
    assert(partial.extent==ExtentState::unchanged);
    assert(partial.read.inspection.records.tail==HistoryTail::partial);
    assert(partial.read.inspection.valid_bytes==48);
    assert(compare_history_extents(before,{})==ExtentState::unavailable);
    assert(!observe_history_extent(nullptr).available);
}

static void invalid_tests() {
    File file(std::tmpfile());
    assert(file);
    assert(inspect_sized_history_file(file.get(),scope).extent==ExtentState::invalid);
    assert(std::ftell(file.get())==0);
    assert(std::fseek(file.get(),static_cast<long>(history_reader_max_extent),
                      SEEK_SET)==0);
    assert(std::fputc(0,file.get())==0);
    std::rewind(file.get());
    auto oversized=inspect_sized_history_file(file.get(),scope);
    assert(oversized.extent==ExtentState::invalid);
    assert(oversized.read.bytes_read==0 && std::ftell(file.get())==0);
    assert(inspect_sized_history_file(file.get(),{{},0}).extent==ExtentState::invalid);
}

int main() {
    inspect_tests();
    extent_tests();
    invalid_tests();
    std::puts("History extent: PASS (logical size, position, change and bounds)");
}
