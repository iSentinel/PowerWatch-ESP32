#pragma once
#include <cstddef>
#include <cstdint>

namespace powerwatch::qa {

enum class HistoryFixtureCase { clean, cancel, corrupt };

struct HistoryFixtureResult {
    bool passed=false;
    std::size_t polls=0,steps=0,stack_bytes=0;
    std::uint64_t elapsed_us=0,max_tick_ms=0;
};

// Test-only, called from a live task with sufficient stack. No SD, VFS
// mount, networking, task launch, or persistent storage.
HistoryFixtureResult run_history_memory_fixture(HistoryFixtureCase scenario);

}
