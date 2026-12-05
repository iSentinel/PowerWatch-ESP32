#include "worker_stack_diagnostics.hpp"
#include <cassert>
#include <cstdio>
#include <cstdarg>
#include <string_view>
namespace {
std::int64_t clock_us=0;
std::uint32_t watermark=1024;
unsigned reads=0,good=0,bad=0;
}
std::int64_t esp_timer_get_time() { return clock_us; }
std::uint32_t uxTaskGetStackHighWaterMark(void* task) {
    assert(!task); ++reads; return watermark;
}
void record_stack_log(bool unavailable,const char* tag,const char* format,...) {
    assert(std::string_view(tag)=="pw_stack");
    va_list args; va_start(args,format);
    assert(std::string_view(va_arg(args,const char*))=="fixture");
    if (unavailable) ++bad;
    else {
        assert(va_arg(args,unsigned)==watermark);
        assert(va_arg(args,unsigned)==8192);
        ++good;
    }
    va_end(args);
}
int main() {
    powerwatch::WorkerStackDiagnostics probe{"fixture",8192};
    clock_us=-1; probe.report(); assert(!reads);
    clock_us=0; probe.report(); assert(reads==1 && good==1);
    clock_us=59999000; probe.report(); assert(reads==1);
    clock_us=60000000; watermark=0; probe.report(); assert(reads==2 && good==2);
    clock_us=120000000; watermark=8193; probe.report(); assert(reads==3 && bad==1);
    clock_us=3600000000LL; watermark=8192; probe.report(); assert(reads==4 && good==3);
    probe.report(); assert(reads==4);
    clock_us=1; probe.report(); assert(reads==5 && good==4);
    std::puts("Worker stack diagnostics: PASS (self, cadence, zero, invalid, clock)");
}
