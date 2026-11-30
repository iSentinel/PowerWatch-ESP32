#include "transport_mailbox.hpp"
#include <cassert>
#include <cstdio>
#include <thread>

using namespace powerwatch;
int main() {
    TransportMailbox m;
    Dispatch job{}, received{};
    Completion result{};
    assert(!m.take(received));
    assert(!m.submit(job));
    job.request = {RequestAction::start, Service::svitlobot, 1};
    assert(!m.submit(job));
    job.request.service = Service::healthchecks;
    assert(m.submit(job));
    assert(!m.submit(job));
    assert(!m.cancel(2));
    assert(m.cancel(1));
    assert(m.take(received));
    assert(received.request.token == 1);
    assert(m.cancellation().load());
    assert(!m.take(received));
    assert(!m.complete(2, {}));
    assert(!m.poll(result));
    assert(m.complete(1, {false, true}));
    assert(!m.submit(job));
    assert(m.poll(result));
    assert(result.token == 1);
    assert(!m.poll(result));
    // Exercise real cross-thread handoffs repeatedly.
    std::thread worker([&] {
        for (unsigned i = 2; i <= 1001; ++i) {
            Dispatch next{};
            while (!m.take(next)) std::this_thread::yield();
            assert(next.request.token == i);
            assert(m.complete(i, {true, true}));
        }
    });
    for (unsigned i = 2; i <= 1001; ++i) {
        job.request.token = i;
        assert(m.submit(job));
        while (!m.poll(result)) std::this_thread::yield();
        assert(result.token == i && result.report.cleanup_ok);
    }
    worker.join();
    job.request.token = 1002;
    assert(m.submit(job));
    assert(m.take(received));
    assert(m.complete(1002, {false, false}));
    assert(m.poll(result));
    assert(m.locked());
    assert(!m.submit(job));
    std::puts("Transport mailbox: PASS (1000 cross-thread handoffs, cancel, cleanup lock)");
}
