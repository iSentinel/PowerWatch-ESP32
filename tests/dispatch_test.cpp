#include "dispatch.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace powerwatch;
namespace {
DispatchSettings fixture() {
    DispatchSettings s{};
    s.svitlobot=true;
    s.supply=Supply::direct_mains;
    s.channel_key="FAKE_KEY";
    return s;
}
void unqualified_replies() {
    const auto s=fixture();
    for (int status : {200,202,204,400,403,404,409}) {
        for (bool exact : {false,true}) {
            DispatchController d;
            assert(d.configure(Service::svitlobot,true,60000,0));
            assert(d.tick(s,59999,true,true).request.action==RequestAction::none);
            const auto r=d.tick(s,60000,true,true);
            assert(r.request.service==Service::svitlobot);
            assert(d.finish(r.request.token,{true,true,false,exact,status,0},60001));
            // No 2xx is qualified as a confirmed application acknowledgement.
            assert(d.tick(s,120000,true,true).request.action==RequestAction::none);
            assert(d.tick(s,300000,true,true).request.action==RequestAction::none);
        }
    }
}
void retry_spacing() {
    const auto s=fixture();
    for (int status : {429,500}) {
        DispatchController d;
        assert(d.configure(Service::svitlobot,true,60000,0));
        const auto r=d.tick(s,60000,true,true);
        assert(r.request.service==Service::svitlobot);
        const std::uint64_t retry=status==429?120000:0;
        assert(d.finish(r.request.token,{true,true,false,false,status,retry},60001));
        const auto due=status==429?180001ULL:120000ULL;
        assert(d.tick(s,due-1,true,true).request.action==RequestAction::none);
        assert(d.tick(s,due,true,true).request.service==Service::svitlobot);
    }
}
}
int main() {
    unqualified_replies();
    retry_spacing();
    DispatchController d;
    DispatchSettings s{};
    s.healthchecks = s.svitlobot = s.custom = true;
    s.uuid = "01234567-89ab-cdef-0123-456789abcdef";
    s.channel_key = "FAKE_KEY";
    s.custom_url = "https://example.org/fixture";
    s.supply = Supply::backup;
    s.health = HealthSignal::healthy;
    assert(!d.configure(Service::ping, true, 60000, 0));
    assert(!d.configure(Service::healthchecks, true, 59999, 0));
    assert(d.configure(Service::healthchecks, true, 60000, 0));
    assert(d.configure(Service::svitlobot, true, 60000, 0));
    assert(d.configure(Service::custom_url, true, 5000, 0));
    assert(d.tick(s, 0, false, true).request.action == RequestAction::none);
    assert(d.tick(s, 0, true, false).request.action == RequestAction::none);
    auto req = d.tick(s, 0, true, true);
    assert(req.request.service == Service::custom_url);
    assert(std::string_view(req.endpoint.data()) == s.custom_url);
    assert(d.finish(req.request.token, {true, true, false, false, 200}, 1));
    req = d.tick(s, 60000, true, true);
    assert(req.request.service == Service::healthchecks);
    assert(!d.finish(req.request.token + 1, {true, true, false, true, 200}, 60001));
    assert(d.finish(req.request.token, {false, true}, 60001));
    req = d.tick(s, 61001, true, true);
    assert(req.request.service == Service::custom_url);
    assert(d.finish(req.request.token, {true, true, false, false, 200}, 61002));
    s.custom = false;
    assert(d.tick(s, 119999, true, true).request.action == RequestAction::none);
    req = d.tick(s, 120000, true, true);
    assert(req.request.service == Service::healthchecks);
    s.healthchecks = false;
    auto cancel = d.tick(s, 120001, true, true);
    assert(cancel.request.action == RequestAction::cancel);
    assert(cancel.request.token == req.request.token);
    assert(d.tick(s, 120002, true, true).request.action == RequestAction::none);
    assert(d.finish(req.request.token, {true, true, false, true, 200}, 120003));
    s.supply = Supply::direct_mains;
    req = d.tick(s, 120004, true, true);
    assert(req.request.service == Service::svitlobot);
    assert(d.finish(req.request.token, {true, true, false, false, 200}, 120005));
    assert(d.tick(s, 200000, true, true).request.action == RequestAction::none);
    s.custom = true;
    req = d.tick(s, 200001, true, true);
    assert(req.request.service == Service::custom_url);
    assert(!d.finish(req.request.token, {true, false}, 200002));
    assert(d.locked());
    assert(d.tick(s, 300000, true, true).request.action == RequestAction::none);
    assert(!d.configure(Service::custom_url, true, 5000, 300000));
    DispatchController changed;
    DispatchSettings config{};
    config.custom = true;
    config.custom_url = "https://example.org/a";
    assert(changed.configure(Service::custom_url, true, 5000, 0));
    auto active = changed.tick(config, 0, true, true);
    config.custom_url = "https://example.org/b";
    assert(changed.tick(config, 1, true, true).request.action == RequestAction::cancel);
    assert(changed.finish(active.request.token, {false, true}, 2));
    std::puts("Dispatch: PASS (gates, throttle, cancellation, cleanup lock)");
}
