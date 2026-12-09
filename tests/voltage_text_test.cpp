#include "voltage_text.hpp"
#include "bot_request.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;
int main() {
    constexpr IPv4 ip{192,168,1,10};
    BoundMeasurement m{ip,{}};
    m.snapshot.observation={{{{230.4F,true},{228.7F,true},{231.2F,true}}},100,true};
    m.snapshot.published_ms=100;
    m.snapshot.state=MainsState::present;
    m.snapshot.last_event={{SupplyChange::baseline,MainsState::unknown,
                           MainsState::present,100,false},1};
    auto v=voltage_projection(ip,m,100,true);
    assert(v.context.admitted && v.context.observation_fresh);
    assert(v.view()=="Є світло\nНапруга\nL1: 230.4 В\nL2: 228.7 В\nL3: 231.2 В");
    DeliveryState state{};
    state.initialized=true; state.bot_id=1; state.chat_id=-123; state.boot_id=1;
    const auto plan=plan_delivery(state,v.context,1,-123);
    BotRequest request{};
    assert(plan.action==DeliveryAction::persist_then_send);
    assert(make_bot_request(plan.next,v.view(),request) && request.method=="sendMessage");
    assert(voltage_projection(ip,m,4101,true).view().empty());
    assert(voltage_projection(ip,m,99,true).view().empty());
    assert(voltage_projection(ip,m,100,false).view().empty());
    assert(voltage_projection({192,168,1,11},m,100,true).view().empty());
    m.snapshot.observation.phases[0]={0,true};
    assert(!voltage_projection(ip,m,100,true).context.admitted);
    m.snapshot.state=MainsState::partial;
    m.snapshot.last_event={{SupplyChange::transition,MainsState::present,
                           MainsState::partial,100,false},2};
    v=voltage_projection(ip,m,100,true);
    assert(v.view().empty() && v.context.observation_fresh &&
           v.context.current==MainsState::partial);
    auto partial=voltage_projection(ip,m,100,true,true);
    assert(partial.view().find("Частково немає світла")==0);
    assert(partial.view().find("L1: 0.0 В\nL2: 228.7 В")!=partial.view().npos);
    m.snapshot.observation.phases[1]={0,true};
    m.snapshot.observation.phases[2]={0,true};
    m.snapshot.state=MainsState::absent;
    m.snapshot.last_event={{SupplyChange::transition,MainsState::partial,
                           MainsState::absent,100,false},3};
    v=voltage_projection(ip,m,100,true);
    assert(v.view().empty() && v.context.current==MainsState::absent);
    auto outage=voltage_projection(ip,m,100,true,true);
    assert(outage.view()=="Світла немає\nНапруга\nL1: 0.0 В\nL2: 0.0 В\nL3: 0.0 В");
    assert(outage.context.publish_nonpresent);
    assert(voltage_projection(ip,m,4101,true,true).view().empty());
    assert(voltage_projection(ip,m,100,false,true).view().empty());
    m.snapshot.observation.phases[0]={401,true};
    assert(!voltage_projection(ip,m,100,true).context.admitted);
    m.snapshot.observation.phases[0]={std::numeric_limits<float>::quiet_NaN(),true};
    assert(!voltage_projection(ip,m,100,true).context.admitted);
    m.snapshot.observation={{{{400,true},{99.96F,true},{230,true}}},100,true};
    m.snapshot.state=MainsState::present;
    m.snapshot.last_event={{SupplyChange::transition,MainsState::absent,
                           MainsState::present,100,false},4};
    v=voltage_projection(ip,m,100,true);
    assert(v.view().find("L1: 400.0 В\nL2: 100.0 В")!=v.view().npos);
    m.snapshot.last_event.event.observed_ms=101;
    assert(!voltage_projection(ip,m,100,true).context.admitted);
    m.snapshot.last_event.event.observed_ms=100;
    m.snapshot.locked=true;
    assert(!voltage_projection(ip,m,100,true).context.admitted);
    std::puts("Telegram voltage projection: PASS (fresh bound values, Ukrainian, no inferred zero)");
}
