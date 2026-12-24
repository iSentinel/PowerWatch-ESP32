#include "telegram_lifecycle.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
struct Driver {
    bool ok=true;
    ChainResult result=ChainResult::idle;
    unsigned configurations=0,steps=0;
    bool configure() { ++configurations; return ok; }
    ChainResult step() { ++steps; return result; }
};
int main() {
    // The bot is shown as working only after Telegram has confirmed it.
    static_assert(confirmed_phase(TelegramPhase::running,false)==TelegramPhase::waiting);
    static_assert(confirmed_phase(TelegramPhase::running,true)==TelegramPhase::running);
    static_assert(confirmed_phase(TelegramPhase::locked,false)==TelegramPhase::locked);
    using P=TelegramPhase;
    Driver d;
    TelegramLifecycle l;
    assert(!l.arm(false) && l.step(d,true,false)==P::disabled);
    assert(l.arm(true) && !l.arm(true));
    assert(l.step(d,false,false)==P::waiting && !d.configurations);
    assert(l.step(d,true,false)==P::running && d.configurations==1 && !d.steps);
    assert(l.step(d,false,false)==P::running && !d.steps);
    assert(l.step(d,true,false)==P::running && d.steps==1);
    d.result=ChainResult::cooldown;
    assert(l.step(d,true,false)==P::running && d.steps==2);
    d.result=ChainResult::locked;
    assert(l.step(d,true,false)==P::locked && d.steps==3);
    assert(l.step(d,true,false)==P::locked && !l.arm(true) && d.steps==3);
    TelegramLifecycle failed;
    d.ok=false;
    assert(failed.arm(true) && failed.step(d,true,false)==P::locked);
    assert(failed.step(d,true,false)==P::locked && d.configurations==2);
    TelegramLifecycle stopped;
    assert(stopped.arm(true) && stopped.step(d,true,true)==P::stopped);
    assert(stopped.step(d,true,false)==P::stopped && !stopped.arm(true));
    assert(d.configurations==2);
    std::puts("Telegram worker lifecycle: PASS (wait, configure-once, pause, stop, lock)");
}
