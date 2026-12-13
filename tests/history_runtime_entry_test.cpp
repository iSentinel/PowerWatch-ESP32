#include "runtime_fixture.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch::qa;
extern "C" void app_main();

static unsigned visited=0;
static bool inject_failure=false;

HistoryFixtureResult powerwatch::qa::run_history_memory_fixture(
    HistoryFixtureCase scenario) {
    const auto index=static_cast<unsigned>(scenario);
    assert(index<3 && !(visited & (1U<<index)));
    visited|=1U<<index;
    HistoryFixtureResult result{};
    result.passed=!(inject_failure && scenario==HistoryFixtureCase::cancel);
    result.polls=7;
    result.steps=7;
    result.stack_bytes=4096;
    return result;
}

int main() {
    app_main();
    assert(visited==7);
    visited=0;
    inject_failure=true;
    app_main();
    assert(visited==7);
    std::puts("History runtime entry: PASS (all scenarios invoked on failure)");
}
