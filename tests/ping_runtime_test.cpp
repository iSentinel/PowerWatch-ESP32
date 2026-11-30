#include "ping_runtime.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
int main() {
    using Action = PingCommand::Action;
    PingRuntime runtime;
    assert(runtime.tick(0, false).action == Action::none);
    auto request = runtime.tick(1, true);
    assert(request.action == Action::start && request.token == 1);
    assert(runtime.tick(2, true).action == Action::none);
    assert(!runtime.finish(2, PingSample::reply, true, 3, true));
    assert(runtime.finish(1, PingSample::reply, true, 3, true));
    assert(runtime.tick(20002, true).action == Action::none);
    request = runtime.tick(20003, true);
    assert(request.token == 2 && request.action == Action::start);
    assert(runtime.finish(2, PingSample::reply, true, 20004, true));
    request = runtime.tick(40004, true);
    assert(runtime.finish(request.token, PingSample::reply, true, 40005, true));
    assert(runtime.state() == PingState::reachable);
    request = runtime.tick(60005, true);
    auto cancel = runtime.tick(60006, false);
    assert(cancel.action == Action::cancel && cancel.token == request.token);
    assert(runtime.state() == PingState::unknown);
    assert(runtime.tick(70000, true).action == Action::none);
    assert(runtime.busy());
    assert(runtime.finish(request.token, PingSample::reply, true, 70001, true));
    assert(runtime.state() == PingState::unknown);
    request = runtime.tick(90001, true);
    assert(runtime.tick(92001, true).action == Action::cancel);
    assert(runtime.finish(request.token, PingSample::timeout, true, 92002, true));
    assert(runtime.state() == PingState::unknown);
    request = runtime.tick(112002, true);
    assert(!runtime.finish(request.token, PingSample::reply, false, 112003, true));
    assert(runtime.locked());
    assert(runtime.tick(200000, true).action == Action::none);
    std::puts("Ping runtime cadence: PASS (23 assertions)");
}
