#include "history_inspection_owner.hpp"
#include <cassert>
#include <memory>
#include <type_traits>

using namespace powerwatch;
static const HistoryScope scope{{192,168,1,10},42};

struct CloseFile {
    void operator()(std::FILE* file) const { std::fclose(file); }
};
using File=std::unique_ptr<std::FILE,CloseFile>;

static File fixture(const HistoryScope& source,bool partial=false) {
    File file(std::tmpfile());
    assert(file);
    HistoryHeader header{};
    HistoryRecord record{};
    assert(encode_history_header(source,header));
    assert(encode_history_record({100,{2300,0,0},3},record));
    assert(std::fwrite(header.data(),1,header.size(),file.get())==header.size());
    const auto size=partial?7:record.size();
    assert(std::fwrite(record.data(),1,size,file.get())==size);
    std::rewind(file.get());
    return file;
}

static void ownership_tests() {
    HistoryInspectionOwner first,second;
    HistoryInspectionOwner::Claim a{},b{},blocked{};
    SizedHistoryInspection view{};
    auto file=fixture(scope);
    assert(!first.begin(a));
    assert(!first.enable({scope.meter,0}));
    assert(first.enable(scope));
    assert(!first.enable(scope));
    assert(first.begin(a));
    assert(!first.begin(blocked));
    assert(!first.disable());
    assert(second.enable(scope) && second.begin(b));
    assert(!first.inspect(b,file.get(),view));
    auto wrong=a;
    ++wrong.scope.boot_id;
    assert(!first.inspect(wrong,file.get(),view));
    assert(std::ftell(file.get())==0);
    assert(first.inspect(a,file.get(),view));
    assert(complete_history_inspection(view));
    assert(view.read.inspection.records.last_ms==100);
    assert(!first.inspect(a,file.get(),view));
    assert(first.disable());
    assert(first.enable({scope.meter,43}));
    assert(first.begin(blocked));
    assert(blocked.sequence>a.sequence);
    assert(!first.inspect(a,file.get(),view));
    std::rewind(file.get());
    assert(first.inspect(blocked,file.get(),view));
    assert(view.read.state==HistoryReadState::rejected);
    assert(first.state()==InspectionOwnerState::faulted);
    assert(!first.begin(a) && !first.disable() && !first.enable(scope));
    std::rewind(file.get());
    assert(second.inspect(b,file.get(),view));
    assert(second.state()==InspectionOwnerState::idle);
}

static void failure_tests() {
    auto file=fixture(scope,true);
    HistoryInspectionOwner owner;
    HistoryInspectionOwner::Claim claim{};
    SizedHistoryInspection view{};
    assert(owner.enable(scope) && owner.begin(claim));
    assert(owner.inspect(claim,file.get(),view));
    assert(view.read.inspection.records.tail==HistoryTail::partial);
    assert(owner.state()==InspectionOwnerState::faulted);
    HistoryInspectionOwner missing;
    assert(missing.enable(scope) && missing.begin(claim));
    assert(missing.inspect(claim,nullptr,view));
    assert(missing.state()==InspectionOwnerState::faulted);
}

int main() {
    static_assert(!std::is_copy_constructible<HistoryInspectionOwner>::value);
    ownership_tests();
    failure_tests();
    std::puts("History inspection owner: PASS (owner-executed scoped reader)");
}
