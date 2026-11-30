#pragma once
#include "ping_policy.hpp"
#include <cstdint>

namespace powerwatch {
struct PingSnapshot {
    PingState state = PingState::unknown;
    std::uint64_t observed_ms = 0;
    bool locked = false;
};

constexpr PingState current_ping(PingSnapshot snapshot, std::uint64_t now,
                                 bool admitted) {
    if (!admitted || snapshot.locked || now < snapshot.observed_ms ||
        now - snapshot.observed_ms > 3000) return PingState::unknown;
    return snapshot.state;
}
}
