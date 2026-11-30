#include "ping_snapshot.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
int main() {
    assert(current_ping({}, 0, false) == PingState::unknown);
    const PingSnapshot s{PingState::reachable, 100, false};
    assert(current_ping(s, 100, true) == PingState::reachable);
    assert(current_ping(s, 3100, true) == PingState::reachable);
    assert(current_ping(s, 3101, true) == PingState::unknown);
    assert(current_ping(s, 99, true) == PingState::unknown);
    assert(current_ping(s, 101, false) == PingState::unknown);
    assert(current_ping({PingState::unreachable, 100, true}, 101, true)
           == PingState::unknown);
    assert(current_ping({PingState::unreachable, 100, false}, 101, true)
           == PingState::unreachable);
    std::puts("Ping snapshot: PASS (8 cases)");
}
