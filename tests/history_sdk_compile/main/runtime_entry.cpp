// Isolated QA entry point. Never included in the production project.
#include "runtime_fixture.hpp"
#include <cstdio>

namespace {
using namespace powerwatch::qa;

bool report(HistoryFixtureCase scenario,const char* name) {
    const auto result=run_history_memory_fixture(scenario);
    std::printf("HISTORY_QA case=%s result=%s polls=%zu steps=%zu "
                "stack_bytes=%zu elapsed_us=%llu max_tick_ms=%llu\n",
                name,result.passed?"PASS":"FAIL",result.polls,result.steps,
                result.stack_bytes,
                static_cast<unsigned long long>(result.elapsed_us),
                static_cast<unsigned long long>(result.max_tick_ms));
    return result.passed;
}
}

extern "C" void app_main() {
    std::puts("HISTORY_QA isolated memory fixture; no storage or network");
    const bool clean=report(HistoryFixtureCase::clean,"clean");
    const bool cancel=report(HistoryFixtureCase::cancel,"cancel");
    const bool corrupt=report(HistoryFixtureCase::corrupt,"corrupt");
    std::printf("HISTORY_QA overall=%s\n",
                clean && cancel && corrupt?"PASS":"FAIL");
}
