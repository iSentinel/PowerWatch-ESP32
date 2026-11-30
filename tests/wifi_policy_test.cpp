#include "wifi_policy.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace powerwatch;
    WifiPolicy p;
    assert(p.state() == WifiState::disabled);
    assert(p.tick(1000) == WifiAction::none);
    assert(p.configure(true, 1000) == WifiAction::none);
    assert(p.tick(1000) == WifiAction::connect);
    const auto first = p.attempt();
    assert(p.tick(15999) == WifiAction::none);
    assert(p.tick(16000) == WifiAction::disconnect);
    assert(p.wait_ms() == 1000);
    p.got_ip(first, 16001);
    assert(p.state() == WifiState::waiting);
    assert(p.tick(16999) == WifiAction::none);
    assert(p.tick(17000) == WifiAction::connect);
    p.got_ip(first, 17001);
    assert(p.state() == WifiState::connecting);
    p.disconnected(p.attempt(), 17002);
    assert(p.wait_ms() == 2000);
    assert(p.tick(19002) == WifiAction::connect);
    p.got_ip(p.attempt(), 19003);
    assert(p.state() == WifiState::online);
    p.disconnected(p.attempt(), 19004);
    assert(p.wait_ms() == 1000);
    assert(p.tick(20004) == WifiAction::connect);
    assert(p.configure(false, 20005) == WifiAction::disconnect);
    p.got_ip(p.attempt(), 20006);
    assert(p.state() == WifiState::disabled);
    assert(p.tick(99999) == WifiAction::none);
    WifiPolicy cap;
    cap.configure(true, 0);
    std::uint64_t now = 0;
    for (unsigned i = 0; i < 12; ++i) {
        assert(cap.tick(now) == WifiAction::connect);
        cap.disconnected(cap.attempt(), now);
        assert(cap.wait_ms() <= WifiPolicy::max_backoff_ms);
        now += cap.wait_ms();
    }
    assert(cap.wait_ms() == WifiPolicy::max_backoff_ms);
    std::puts("Wi-Fi policy: PASS (20 assertions + 24 backoff assertions)");
}
