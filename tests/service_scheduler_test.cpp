#include "service_scheduler.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;

int main() {
    ServiceScheduler s;
    assert(s.tick(0, true, true).action == RequestAction::none);
    assert(!s.configure(Service::count, true, 60000, 0));
    assert(!s.configure(Service::svitlobot, true, 4999, 0));
    assert(s.configure(Service::svitlobot, true, 60000, 0));
    assert(s.configure(Service::healthchecks, true, 60000, 0));
    assert(s.tick(0, false, true).action == RequestAction::none);
    assert(s.tick(0, true, false).action == RequestAction::none);
    auto first = s.tick(0, true, true);
    assert(first.action == RequestAction::start && first.service == Service::svitlobot);
    assert(s.busy());
    assert(!s.configure(Service::svitlobot, false, 0, 0));
    assert(s.tick(9999, true, true).action == RequestAction::none);
    assert(!s.finish(first.token + 1, RequestResult::success, 9999));
    auto cancel = s.tick(10000, true, true);
    assert(cancel.action == RequestAction::cancel && cancel.token == first.token);
    assert(s.tick(11000, true, true).action == RequestAction::none);
    assert(s.finish(first.token, RequestResult::success, 11000));
    assert(!s.busy());
    auto second = s.tick(11000, true, true);
    assert(second.service == Service::healthchecks);
    assert(s.finish(second.token, RequestResult::success, 11001));
    assert(s.tick(11999, true, true).action == RequestAction::none);
    auto retry = s.tick(12000, true, true);
    assert(retry.service == Service::svitlobot);
    assert(!s.finish(first.token, RequestResult::success, 12000));
    assert(s.finish(retry.token, RequestResult::rate_limited, 12000, 90000));
    assert(s.tick(11999, true, true).action == RequestAction::none);
    assert(s.tick(71000, true, true).action == RequestAction::none);
    auto health = s.tick(71001, true, true);
    assert(health.service == Service::healthchecks);
    assert(s.tick(71002, false, true).action == RequestAction::cancel);
    assert(s.tick(71003, true, true).action == RequestAction::none);
    assert(s.finish(health.token, RequestResult::transient_failure, 71003));
    health = s.tick(72003, true, true);
    assert(health.service == Service::healthchecks);
    assert(s.finish(health.token, RequestResult::success, 72004));
    assert(s.tick(101999, true, true).action == RequestAction::none);
    retry = s.tick(102000, true, true);
    assert(retry.service == Service::svitlobot);
    assert(s.finish(retry.token, RequestResult::success, 102001));
    assert(s.configure(Service::svitlobot, false, 0, 102001));

    ServiceScheduler cap;
    assert(cap.configure(Service::ping, true, 5000, 0));
    std::uint64_t now = 0;
    for (unsigned i = 0; i < 14; ++i) {
        auto req = cap.tick(now, true, true);
        assert(req.service == Service::ping);
        assert(cap.finish(req.token, RequestResult::transient_failure, now));
        const auto delay = i < 9 ? 1000ULL << i : ServiceScheduler::max_backoff_ms;
        assert(cap.tick(now + delay - 1, true, true).action == RequestAction::none);
        now += delay;
    }
    ServiceScheduler permanent;
    assert(permanent.configure(Service::custom_url, true, 5000, 0));
    auto rejected = permanent.tick(0, true, true);
    assert(rejected.service == Service::custom_url);
    assert(permanent.finish(rejected.token, RequestResult::permanent_failure, 1));
    assert(permanent.tick(100000, true, true).action == RequestAction::none);
    assert(permanent.configure(Service::custom_url, true, 5000, 100000));
    assert(permanent.tick(100000, true, true).service == Service::custom_url);

    ServiceScheduler overflow;
    const auto max = std::numeric_limits<std::uint64_t>::max();
    assert(overflow.configure(Service::custom_url, true, 5000, max - 1000));
    auto req = overflow.tick(max - 1000, true, true);
    assert(req.service == Service::custom_url);
    assert(overflow.finish(req.token, RequestResult::rate_limited, max - 999, max));
    assert(overflow.tick(max - 1, true, true).action == RequestAction::none);
    std::puts("Service scheduler: PASS (single owner, cancellation, fairness, backoff, overflow)");
}
