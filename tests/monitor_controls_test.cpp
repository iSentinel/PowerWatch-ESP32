#include "monitor_controls.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
int main() {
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
