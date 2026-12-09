#include "hybrid_display.hpp"
#include "voltage_text.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace powerwatch;
namespace {
constexpr IPv4 meter{192,168,1,10}, router{192,168,1,1};
constexpr HybridConfig config{true,true,true,meter,router,
    "01234567-89ab-cdef-0123-456789abcdef"};
using H=ShellyHealth;
using L=MonitorStatus;
using M=MainsState;
using I=MessageIntent;
using P=PingSample;
struct Fixture {
    MeasurementRuntime runtime;
    std::uint64_t now=1;
    BoundMeasurement sample(float a,float b,float c) {
        assert(runtime.begin(now,true));
        runtime.finish({{{{a,true},{b,true},{c,true}}},now,true},
                       true,true,now+1,true);
        ++now;
        const BoundMeasurement result{meter,runtime.snapshot(now)};
        now+=MeasurementRuntime::interval_ms;
        return result;
    }
    void expect(BoundMeasurement m,H health,L lcd,M state,bool post,
                bool connected=true) {
        const auto at=m.snapshot.published_ms;
        const PairedPingSnapshot pair{meter,router,PingState::unknown,
                                     PingState::unknown,at,false};
        assert(hybrid_health(config,m,pair,at,connected)==health);
        const auto view=hybrid_display_model(config,m,pair,at,connected);
        assert(view.status==lcd);
        const auto projected=voltage_projection(meter,m,at,connected);
        assert(projected.context.current==state);
        assert(!projected.view().empty()==post);
        const auto dispatch=power_check_settings(config,health);
        assert(dispatch.healthchecks==(health!=H::unknown));
        assert(dispatch.health==power_health_signal(health));
    }
};
void measured_cycle() {
    Fixture f;
    for (int i=0;i<2;++i)
        f.expect(f.sample(230,231,229),H::unknown,L::pending,M::unknown,false);
    auto m=f.sample(230,231,229);
    f.expect(m,H::measured_present,L::present,M::present,true);
    assert(m.snapshot.last_event.sequence==1);
    auto ctx=voltage_projection(meter,m,m.snapshot.published_ms,true).context;
    assert(message_intent(ctx)==I::create);
    for (int i=0;i<2;++i)
        f.expect(f.sample(0,231,229),H::unknown,L::pending,M::unknown,false);
    m=f.sample(0,231,229);
    f.expect(m,H::measured_partial,L::partial,M::partial,false);
    assert(m.snapshot.last_event.sequence==2);
    for (int i=0;i<2;++i)
        f.expect(f.sample(0,0,0),H::unknown,L::pending,M::unknown,false);
    m=f.sample(0,0,0);
    f.expect(m,H::measured_absent,L::absent,M::absent,false);
    assert(m.snapshot.last_event.sequence==3);
    for (int i=0;i<2;++i)
        f.expect(f.sample(230,230,230),H::unknown,L::pending,M::unknown,false);
    m=f.sample(230,230,230);
    f.expect(m,H::measured_present,L::present,M::present,true);
    ctx=voltage_projection(meter,m,m.snapshot.published_ms,true).context;
    ctx.identity_known=true; ctx.previous_sequence=3;
    assert(ctx.event_sequence==4 && message_intent(ctx)==I::create);
    m=f.sample(231,230,230);
    ctx=voltage_projection(meter,m,m.snapshot.published_ms,true).context;
    ctx.identity_known=true; ctx.previous_sequence=4;
    assert(message_intent(ctx)==I::edit);
}
void lost_continuity() {
    Fixture f;
    f.sample(230,230,230); f.sample(230,230,230);
    const auto previous=f.sample(230,230,230);
    f.expect(previous,H::unknown,L::unknown,M::unknown,false,false);
    assert(!f.runtime.begin(f.now,false));
    const auto missing=f.runtime.snapshot(f.now);
    assert(missing.last_event.sequence==2 && missing.last_event.event.continuity_lost);
    f.expect({meter,missing},H::unknown,L::unknown,M::unknown,false);
    f.expect(f.sample(230,230,230),H::unknown,L::pending,M::unknown,false);
    f.expect(f.sample(230,230,230),H::unknown,L::pending,M::unknown,false);
    const auto restored=f.sample(230,230,230);
    f.expect(restored,H::measured_present,L::present,M::present,true);
    auto ctx=voltage_projection(meter,restored,restored.snapshot.published_ms,true).context;
    assert(ctx.event_sequence==3 && ctx.event.change==SupplyChange::baseline &&
           ctx.event.continuity_lost);
    ctx.identity_known=true; ctx.previous_sequence=2;
    assert(message_intent(ctx)==I::reconcile);
}
void stale_rpc_and_fresh_ping() {
    Fixture f;
    f.sample(230,230,230); f.sample(230,230,230);
    const auto m=f.sample(230,230,230);
    const auto at=m.snapshot.published_ms;
    for (auto age:{4000ULL,4001ULL,15001ULL}) {
        const auto now=at+age;
        const PairedPingSnapshot pair{meter,router,PingState::unreachable,
                                      PingState::reachable,now,false};
        const auto health=hybrid_health(config,m,pair,now,true);
        const auto view=hybrid_display_model(config,m,pair,now,true);
        const auto projected=voltage_projection(meter,m,now,true);
        if (age==4000) {
            assert(health==H::measured_present && view.status==L::present);
            assert(projected.context.admitted && !projected.view().empty());
        } else {
            assert(health==H::suspected_outage && view.status==L::suspected_outage);
            for (const auto& v:view.voltage)
                assert(std::string_view(v.data())=="--.- V");
            assert(!projected.context.admitted && projected.view().empty());
            assert(power_check_settings(config,health).health==HealthSignal::unhealthy);
        }
        assert(hybrid_health(config,m,pair,now,false)==H::unknown);
        assert(!voltage_projection(meter,m,now,false).context.admitted);
        auto unverified=config;
        unverified.direct_mains_verified=false;
        if (age>4000) {
            assert(hybrid_health(unverified,m,pair,now,true)==H::unknown);
            assert(!power_check_settings(unverified,H::unknown).healthchecks);
        }
    }
}
void inferred_outage() {
    PairedPing ping(meter,router);
    for (auto t:{1ULL,21001ULL,42001ULL}) {
        assert(ping.begin(t,true));
        assert(ping.finish(P::timeout,P::reply,true,t+1000,true));
    }
    const auto at=43001ULL;
    const auto pair=ping.snapshot(at);
    BoundMeasurement missing{meter,{}};
    assert(hybrid_health(config,missing,pair,at,true)==H::suspected_outage);
    const auto view=hybrid_display_model(config,missing,pair,at,true);
    assert(view.status==L::suspected_outage);
    for (const auto& row:view.voltage) assert(std::string_view(row.data())=="--.- V");
    assert(!voltage_projection(meter,missing,at,true).context.admitted);
    assert(power_check_settings(config,H::suspected_outage).health==HealthSignal::unhealthy);
    assert(hybrid_health(config,missing,pair,at+3001,true)==H::unknown);
    assert(hybrid_health(config,missing,pair,at,false)==H::unknown);
    auto invalid=missing;
    invalid.snapshot.observation={{{{401,true},{230,true},{230,true}}},at,true};
    invalid.snapshot.published_ms=at;
    assert(hybrid_health(config,invalid,pair,at,true)==H::unknown);
    assert(hybrid_display_model(config,invalid,pair,at,true).status==L::unknown);
    assert(!ping.begin(at-1,true));
    const auto locked=ping.snapshot(at+1);
    assert(locked.locked);
    assert(hybrid_health(config,missing,locked,at+1,true)==H::unknown);
    assert(hybrid_display_model(config,missing,locked,at+1,true).status==L::unknown);
    assert(!power_check_settings(config,hybrid_health(config,missing,locked,at+1,true)).healthchecks);

}
}
int main() {
    measured_cycle(); lost_continuity(); inferred_outage(); stale_rpc_and_fresh_ping();
    std::puts("Cardless local integration: PASS (phase loss, outage, restore, edits, Wi-Fi gap, inference)");
}
