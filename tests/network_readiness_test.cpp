#include "network_readiness.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
int main() {
    assert(!network_ready({}, 0));
    assert(!network_ready({false, 100}, 100));
    assert(network_ready({true, 100}, 100));
    assert(network_ready({true, 100}, 1100));
    assert(!network_ready({true, 100}, 1101));
    assert(!network_ready({true, 100}, 99));
    assert(!network_ready({false, 200}, 201));
    std::puts("Network readiness: PASS (7 cases)");
}
