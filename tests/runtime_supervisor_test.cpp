#include "runtime_supervisor.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
struct Driver {
    TransportMailbox mailbox;
    unsigned submissions = 0;
    bool reject = false;
    bool submit(const Dispatch& command, bool network, bool time) {
        if (reject || !network || !time) return false;
        ++submissions;
        return mailbox.submit(command);
    }
    bool cancel(std::uint64_t token) { return mailbox.cancel(token); }
    bool poll(Completion& result) { return mailbox.poll(result); }
};

int main() {
    RuntimeSupervisor s;
    Driver driver;
    DispatchSettings config{};
    config.custom = true;
    config.custom_url = "https://example.invalid/fixture";
    assert(!s.configure(Service::svitlobot, true, 60000, 0));
    RuntimeSupervisor denied;
    Driver blocked;
    DispatchSettings unqualified{};
    unqualified.svitlobot=true;
    unqualified.supply=Supply::direct_mains;
    unqualified.channel_key="FAKE_KEY";
    assert(!denied.configure(Service::svitlobot,true,60000,0));
    denied.step(blocked,unqualified,60000,true,true);
    denied.step(blocked,unqualified,120000,true,true);
    assert(!blocked.submissions && !denied.busy());
    Dispatch raw{};
    raw.request={RequestAction::start,Service::svitlobot,1};
    assert(svitlobot_endpoint(raw.endpoint,true,Supply::direct_mains,"FAKE_KEY"));
    assert(!blocked.mailbox.submit(raw));
    assert(!blocked.mailbox.take(raw));
    assert(s.configure(Service::custom_url, true, 5000, 0));
    s.step(driver, config, 0, false, true);
    assert(!s.busy());
    s.step(driver, config, 1, true, true);
    assert(s.busy() && driver.submissions == 1);
    Dispatch job{};
    assert(driver.mailbox.take(job));
    s.step(driver, config, 2, false, true);
    assert(driver.mailbox.cancellation().load());
    s.step(driver, config, 10000, true, true);
    assert(s.busy() && driver.submissions == 1);
    assert(driver.mailbox.complete(job.request.token, {false, true}));
    s.step(driver, config, 10001, true, true);
    assert(!s.busy() && !s.locked());
    s.step(driver, config, 11001, true, true);
    assert(s.busy() && driver.submissions == 2);
    assert(driver.mailbox.take(job));
    assert(driver.mailbox.complete(job.request.token, {false, false}));
    s.step(driver, config, 11002, true, true);
    assert(s.locked());
    s.step(driver, config, 99999, true, true);
    assert(driver.submissions == 2);

    RuntimeSupervisor retry;
    Driver unavailable;
    unavailable.reject = true;
    assert(retry.configure(Service::custom_url, true, 5000, 0));
    retry.step(unavailable, config, 0, true, true);
    assert(!retry.busy() && !retry.locked());
    unavailable.reject = false;
    retry.step(unavailable, config, 999, true, true);
    assert(!retry.busy());
    retry.step(unavailable, config, 1000, true, true);
    assert(retry.busy());
    std::puts("Runtime supervisor: PASS (admission, cancel, cleanup, retry)");
}
