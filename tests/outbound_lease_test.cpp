#include "outbound_lease.hpp"
#include <cassert>
#include <cstdio>
#include <thread>
using namespace powerwatch;
int main() {
    OutboundArbiter owner;
    {
        OutboundArbiter::Lease first(owner);
        assert(first && !owner.locked());
        std::thread contender([&] {
            OutboundArbiter::Lease second(owner);
            assert(!second && !owner.locked());
            second.cleanup_failed();
        });
        contender.join();
    }
    {
        OutboundArbiter::Lease next(owner);
        assert(next);
        next.cleanup_failed();
        assert(!owner.locked());
    }
    assert(owner.locked());
    OutboundArbiter::Lease denied(owner);
    assert(!denied);
    std::puts("Outbound HTTPS lease: PASS (cross-thread contention, release, cleanup latch)");
}
