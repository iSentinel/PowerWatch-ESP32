#include "monitor_controls.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
// A press is observed on the debounced release, not on the raw edge.
static MonitorAction gesture(MonitorControls& controls, std::uint64_t at,
                             std::uint64_t duration) {
    using A=MonitorAction;
    assert(controls.update(true,at)==A::none);
    assert(controls.update(true,at+39)==A::none);
    assert(controls.update(true,at+40)==A::none);
    assert(controls.update(false,at+duration)==A::none);
    assert(controls.update(false,at+duration+39)==A::none);
    return controls.update(false,at+duration+40);
}

static void repeated_controls() {
    using A=MonitorAction;
    using P=MonitorPage;
    MonitorControls controls;
    assert(controls.update(false,0)==A::none);
    assert(gesture(controls,100,999)==A::backlight);
    assert(controls.update(false,1200)==A::none);
    assert(gesture(controls,1300,1000)==A::screen);
    assert(controls.update(false,2400)==A::none);
    P page=P::pattern;
    for (unsigned i=0;i<20;++i) {
        const auto at=3000+2000ULL*i;
        assert(gesture(controls,at,1200)==A::screen);
        page=next_monitor_page(page,false);
        assert(page==(i%2==0?P::voltage:P::pattern));
        assert(controls.update(false,at+1500)==A::none);
    }
    assert(page==P::pattern);
    // A clock regression while held cannot emit a stale release.
    assert(controls.update(true,45000)==A::none);
    assert(controls.update(true,45040)==A::none);
    assert(controls.update(true,1)==A::none);
    assert(controls.update(false,2)==A::none);
    assert(controls.update(false,42)==A::none);
    assert(gesture(controls,100,100)==A::backlight);
}

int main() {
    repeated_controls();
    using A = MonitorAction;
    MonitorControls c;
    assert(c.update(true,0)==A::none);
    assert(c.update(true,5000)==A::none);
    assert(c.update(false,5010)==A::none);
    assert(c.update(false,5050)==A::none);
    assert(c.update(true,5060)==A::none);
    assert(c.update(false,5070)==A::none);
    assert(c.update(true,5080)==A::none);
    assert(c.update(true,5120)==A::none);
    assert(c.update(false,5200)==A::none);
    assert(c.update(false,5240)==A::backlight);
    assert(c.update(false,5300)==A::none);
    assert(c.update(true,6000)==A::none);
    assert(c.update(true,6040)==A::none);
    assert(c.update(true,9000)==A::none);
    assert(c.update(false,9010)==A::none);
    assert(c.update(false,9050)==A::screen);
    assert(c.update(true,1)==A::none);
    assert(c.update(false,2)==A::none);
    assert(c.update(false,42)==A::none);
    using P=MonitorPage;
    assert(next_monitor_page(P::pattern,false)==P::voltage);
    assert(next_monitor_page(P::voltage,false)==P::pattern);
    assert(next_monitor_page(P::pattern,true)==P::voltage);
    assert(next_monitor_page(P::voltage,true)==P::schedule);
    assert(next_monitor_page(P::schedule,true)==P::pattern);
    assert(next_monitor_page(P::schedule,false)==P::pattern);
    MonitorRefresh refresh;
    MonitorModel first{}, changed{};
    changed.network=true;
    assert(refresh.due(first,100));
    refresh.displayed(first,100);
    assert(!refresh.due(first,1000));
    assert(!refresh.due(changed,599));
    assert(refresh.due(changed,600));
    assert(!refresh.due(changed,99));
    refresh.displayed(changed,600);
    assert(!refresh.due(changed,1200));
    refresh.invalidate();
    assert(refresh.due(changed,1200));
    std::puts("Monitor controls: PASS (debounce, long press, boot hold, refresh)");
}
