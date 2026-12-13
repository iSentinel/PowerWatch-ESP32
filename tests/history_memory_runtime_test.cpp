#include "runtime_fixture.hpp"
#include "esp_timer.h"
#include "freertos/task.h"
#include <cassert>
#include <cstdio>

struct tskTaskControlBlock {};
static tskTaskControlBlock task;
static std::int64_t now_us=0;
static std::int64_t advance_us=0;
static unsigned water=4096;
static bool owner_present=true;

TaskHandle_t xTaskGetCurrentTaskHandle() { return owner_present?&task:nullptr; }
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t caller) {
    assert(!caller);
    return water;
}
std::int64_t esp_timer_get_time() {
    const auto value=now_us;
    now_us+=advance_us;
    return value;
}
void vTaskDelay(int ms) { now_us+=ms*1000; }

using namespace powerwatch::qa;

int main() {
    const auto clean=run_history_memory_fixture(HistoryFixtureCase::clean);
    assert(clean.passed && clean.steps==7 && clean.polls==7);
    const auto cancel=run_history_memory_fixture(HistoryFixtureCase::cancel);
    assert(cancel.passed && cancel.steps==2 && cancel.polls==3);
    const auto corrupt=run_history_memory_fixture(HistoryFixtureCase::corrupt);
    assert(corrupt.passed && corrupt.steps==3 && corrupt.polls==3);
    water=1024;
    assert(!run_history_memory_fixture(HistoryFixtureCase::clean).passed);
    water=4096;
    advance_us=60000;
    assert(!run_history_memory_fixture(HistoryFixtureCase::clean).passed);
    advance_us=0;
    owner_present=false;
    assert(!run_history_memory_fixture(HistoryFixtureCase::clean).passed);
    std::puts("History memory runtime: PASS (3 scenarios, 3 rejection gates; mock SDK)");
}
