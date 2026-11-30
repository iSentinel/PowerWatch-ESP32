#include "local_subnet.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
int main() {
    constexpr IPv4 local{192,168,1,10}, mask{255,255,255,192};
    assert(local_unicast({192,168,1,20}, local, mask));
    assert(!local_unicast(local, local, mask));
    assert(!local_unicast({192,168,1,63}, local, mask));
    assert(!local_unicast({192,168,1,64}, local, mask));
    assert(!local_unicast({192,168,1,65}, local, mask));
    assert(!local_unicast({192,168,1,20}, local, {255,0,255,0}));
    assert(!local_unicast({192,168,1,20}, local, {0,0,0,0}));
    assert(!local_unicast({192,168,1,11}, local, {255,255,255,254}));
    assert(!local_unicast({192,168,1,11}, local, {255,255,255,255}));
    assert(local_unicast({10,1,2,9}, {10,1,2,10}, {255,255,255,252}));
    assert(!local_unicast({10,1,2,11}, {10,1,2,10}, {255,255,255,252}));
    assert(!local_unicast({8,8,8,8}, local, mask));
    std::puts("Local subnet admission: PASS (12 cases)");
}
