#pragma once
#include <cstdint>

namespace powerwatch {
struct NetworkSnapshot {
    bool online = false;
    std::uint64_t observed_ms = 0;
};

// A stopped or stalled producer must not leave an indefinitely true gate.
constexpr bool network_ready(NetworkSnapshot snapshot, std::uint64_t now) {
    return snapshot.online && now >= snapshot.observed_ms &&
           now - snapshot.observed_ms <= 1000;
}
}
