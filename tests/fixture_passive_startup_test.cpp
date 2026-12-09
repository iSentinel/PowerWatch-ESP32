#include "fixture_entropy_evidence.hpp"
#include <array>
#include <cassert>
#include <cstring>

extern "C" void app_main();
namespace {
std::array<std::uint32_t,5> regs{};
unsigned reads=0,markers=0;
bool inactive=false;
}
std::uint32_t fixture_mock_reg(unsigned reg) {
    assert(reg<5);
    ++reads;
    return regs.at(reg);
}
void record_stack_log(bool unavailable,const char* tag,const char* format,...) {
    assert(!unavailable && std::strcmp(tag,"pw_tls_ro")==0);
    assert(std::strcmp(format,inactive?
        "TLS read-only diagnostic: source=inactive; no activation":
        "TLS read-only diagnostic: source=unknown; no activation")==0);
    ++markers;
}
int main() {
    regs={0,1U<<28,0,0,1U<<10};
    inactive=true;
    app_main();
    assert(reads==10 && markers==1);
    inactive=false;
    regs={1U<<28,0,1U<<31,3U<<29,1U<<10};
    app_main();
    assert(reads==20 && markers==2);
    regs={0,1U<<28,1U<<31,0,0};
    app_main();
    assert(reads==30 && markers==3);
}
