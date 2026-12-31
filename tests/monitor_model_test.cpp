#include "monitor_model.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

using namespace powerwatch;
static void test_publication() {
    Observation reading{{{{230, true}, {0, true}, {231, true}}}, 100, true};
    MonitorModel view{};
    VoltagePublication publication{};
    assert(!publication.update(reading, view));
    view.level = {VoltageLevel::normal, VoltageLevel::absent, VoltageLevel::normal};
    assert(publication.update(reading, view));
    assert(publication.available[1]);  // A measured zero is valid.
    assert(!publication.update(reading, view));
    assert(publication.update(reading, {}));  // Expired without a new RPC.
    for (bool valid : publication.available) assert(!valid);
    assert(!publication.update(reading, {}));
    assert(publication.update(reading, view));  // Network restored.
    reading.observed_ms++;
    assert(publication.update(reading, view));
    reading.phases[2].volts = 401;
    assert(publication.update(reading, view));
    assert(!publication.available[2] && publication.available[0]);
    reading.received = false;
    assert(publication.update(reading, view));
    assert(!publication.available[0]);
}

int main() {
    test_publication();
    Observation o{{{{230.25F,true},{0,true},{231.9F,true}}},100,true};
    auto view=monitor_model(o,MainsState::partial,100,true,true);
    assert(view.status==MonitorStatus::partial);
    assert(std::string_view(view.voltage[0].data())=="230.3 V");
    assert(std::string_view(view.voltage[1].data())=="0.0 V");
    assert(std::string_view(view.voltage[2].data())=="231.9 V");
    assert(monitor_model(o,MainsState::present,100,true,true).status==MonitorStatus::pending);
    assert(monitor_model(o,MainsState::unknown,100,true,true).status==MonitorStatus::pending);
    o.phases[0].valid=false;
    view=monitor_model(o,MainsState::partial,100,true,true);
    assert(view.status==MonitorStatus::unknown);
    assert(std::string_view(view.voltage[0].data())=="--.- V");
    assert(std::string_view(view.voltage[1].data())=="0.0 V");
    for (float invalid : {-1.0F,401.0F,std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()}) {
        o.phases[0]={invalid,true};
        view=monitor_model(o,MainsState::partial,100,true,true);
        assert(view.status==MonitorStatus::unknown);
        assert(std::string_view(view.voltage[0].data())=="--.- V");
    }
    o.phases={{{400,true},{9.96F,true},{99.96F,true}}};
    view=monitor_model(o,MainsState::partial,100,true,true);
    assert(std::string_view(view.voltage[0].data())=="400.0 V");
    assert(std::string_view(view.voltage[1].data())=="10.0 V");
    assert(std::string_view(view.voltage[2].data())=="100.0 V");
    o.phases={{{0,true},{0,true},{0,true}}};
    assert(monitor_model(o,MainsState::absent,15100,true,true).status==MonitorStatus::absent);
    for (auto invalid : {monitor_model(o,MainsState::absent,15101,true,true),
                         monitor_model(o,MainsState::absent,99,true,true),
                         monitor_model(o,MainsState::absent,100,false,true),
                         monitor_model(o,MainsState::absent,100,true,false)}) {
        assert(invalid.status==MonitorStatus::unknown);
        for (auto row : invalid.voltage) assert(std::string_view(row.data())=="--.- V");
    }
    std::puts("Monitor model: PASS (zero, unknown, pending, range, freshness)");
}
