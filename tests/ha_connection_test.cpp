#include "ha_qa_smoke.hpp"
#include "mqtt_dispatch.hpp"
#include "mqtt_retirement.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::ha;
using namespace powerwatch::management;
namespace {
constexpr std::string_view id="1234567890abcdef";
constexpr ConnectionAdmission yes{true,true,true,true,true};
struct Fixture {
    ConnectionOwner owner;
    DeviceStatus status{};
    PublicationTicket ticket{};
    Message message{};
    Fixture() {
        status.network=true; status.uptime_ms=1000;
        assert(owner.configure(id));
        assert(owner.reserve(yes,1000));
    }
    bool next() { return owner.next(yes,status,1000,65535,ticket,message); }
    bool ack() { return owner.acknowledge(yes,ticket,1000,true); }
};
void reconnect() {
    Fixture f;
    assert(f.next());
    const auto old=f.ticket;
    f.owner.disconnected();
    assert(f.owner.state()==ConnectionState::cleanup);
    assert(!f.owner.reserve(yes,1000));
    assert(f.owner.retired(true));
    assert(f.owner.reserve(yes,1000) && f.owner.generation()==2);
    assert(f.next() && f.ticket.connection==2);
    assert(!f.owner.acknowledge(yes,old,1000,true));
    assert(f.owner.state()==ConnectionState::cleanup);
    assert(f.owner.retired(true));
    assert(f.owner.reserve(yes,1000) && f.owner.generation()==3);
    for(unsigned i=0;i<startup_items;++i) assert(f.next() && f.ack());
    assert(f.owner.state()==ConnectionState::online);
    assert(!f.next());
    f.owner.disconnected();
    assert(f.owner.retired(true));
    assert(f.owner.state()==ConnectionState::idle);
}
void admission() {
    ConnectionOwner owner;
    assert(!owner.reserve(yes,1000));
    assert(!owner.configure("bad"));
    assert(owner.configure(id));
    assert(!owner.configure(id));
    for(unsigned i=0;i<5;++i) {
        auto gate=yes;
        if(i==0) gate.enabled=false;
        if(i==1) gate.network=false;
        if(i==2) gate.broker_verified=false;
        if(i==3) gate.identity_exclusive=false;
        if(i==4) gate.will_configured=false;
        assert(!owner.reserve(gate,1000));
        Fixture f;
        assert(f.next());
        assert(!f.owner.acknowledge(gate,f.ticket,1000,true));
        assert(f.owner.state()==ConnectionState::cleanup);
    }
    assert(owner.generation()==0);
}
void failures() {
    Fixture f;
    assert(f.next());
    assert(!f.owner.poll(yes,4000));
    assert(!f.owner.retired(false));
    assert(f.owner.state()==ConnectionState::locked);
    assert(!f.owner.reserve(yes,4000));
    Fixture online;
    for(unsigned i=0;i<startup_items;++i) assert(online.next() && online.ack());
    auto gate=yes; gate.network=false;
    assert(!online.owner.poll(gate,1001));
    assert(online.owner.state()==ConnectionState::cleanup);
    assert(online.owner.retired(true));
}
void start_online(Fixture& f) {
    for(unsigned i=0;i<startup_items;++i) assert(f.next() && f.ack());
    assert(f.owner.state()==ConnectionState::online);
}
void periodic() {
    Fixture f; start_online(f);
    assert(!f.owner.next(yes,f.status,5999,65535,f.ticket,f.message));
    assert(f.owner.state()==ConnectionState::online);
    f.status.uptime_ms=6000;
    f.status.voltage={2302,0,no_voltage};
    const char* expected[]={"230.2","0.0","None"};
    for(unsigned i=0;i<3;++i) {
        assert(f.owner.next(yes,f.status,6000+i,65535,f.ticket,f.message));
        assert(f.ticket.connection==1 && f.ticket.ordinal==9+i);
        assert(std::string_view(f.message.payload.data())==expected[i]);
        assert(!f.message.retain);
        assert(f.owner.acknowledge(yes,f.ticket,6000+i,true));
        f.status.voltage={2222,2222,2222};
    }
    assert(!f.owner.next(yes,f.status,11001,65535,f.ticket,f.message));
    f.status.uptime_ms=11002;
    assert(f.owner.next(yes,f.status,11002,65535,f.ticket,f.message));
    assert(f.ticket.ordinal==12);
    assert(std::string_view(f.message.payload.data())=="222.2");
    assert(f.owner.acknowledge(yes,f.ticket,11002,true));
}
void periodic_failures() {
    for(unsigned fault=0;fault<6;++fault) {
        Fixture f; start_online(f);
        f.status.uptime_ms=6000;
        if(fault==0) {
            f.status.uptime_ms=4999;
            assert(!f.owner.next(yes,f.status,6000,65535,f.ticket,f.message));
        } else {
            assert(f.owner.next(yes,f.status,6000,65535,f.ticket,f.message));
            if(fault==1) assert(!f.owner.poll(yes,7001));
            if(fault==2) {
                f.ticket.ordinal=8;
                assert(!f.owner.acknowledge(yes,f.ticket,6000,true));
            }
            if(fault==3) assert(!f.owner.acknowledge(yes,f.ticket,5999,true));
            if(fault==4) assert(!f.owner.acknowledge(yes,f.ticket,6000,false));
            if(fault==5) assert(!f.owner.next(yes,f.status,6000,65535,f.ticket,f.message));
        }
        assert(f.owner.state()==ConnectionState::cleanup);
        assert(f.owner.retired(true));
    }
}
void retirement() {
    for(unsigned ids=1;ids<=3;++ids) {
        Fixture f; start_online(f);
        assert(f.owner.next(yes,f.status,1000,ids,f.ticket,f.message));
        assert(f.ticket.ordinal==9 && f.message.retain &&
               std::string_view(f.message.payload.data())=="offline");
        assert(!f.owner.offline_confirmed());
        assert(f.ack() && f.owner.offline_confirmed());
        assert(f.owner.state()==ConnectionState::cleanup);
        assert(!f.owner.reserve(yes,1000));
        assert(f.owner.retired(true) && f.owner.reserve(yes,1000));
        assert(!f.owner.offline_confirmed());
    }
    Fixture empty; start_online(empty);
    assert(!empty.owner.next(yes,empty.status,1000,0,empty.ticket,empty.message));
    assert(empty.owner.state()==ConnectionState::cleanup && !empty.owner.offline_confirmed());
    Fixture short_start;
    assert(short_start.next() && short_start.ack());
    assert(!short_start.owner.next(yes,short_start.status,1000,7,
                                   short_start.ticket,short_start.message));
    assert(short_start.owner.state()==ConnectionState::cleanup);
}
void retirement_failures() {
    for(unsigned fault=0;fault<4;++fault) {
        Fixture f; start_online(f);
        assert(f.owner.next(yes,f.status,1000,1,f.ticket,f.message));
        if(fault==0) assert(!f.owner.poll(yes,4000));
        if(fault==1) assert(!f.owner.acknowledge(yes,f.ticket,1000,false));
        if(fault==2) { ++f.ticket.ordinal; assert(!f.ack()); }
        if(fault==3) f.owner.disconnected();
        assert(f.owner.state()==ConnectionState::cleanup && !f.owner.offline_confirmed());
        assert(!f.owner.retired(false));
        assert(f.owner.state()==ConnectionState::locked);
    }
    Fixture partial; start_online(partial);
    partial.status.uptime_ms=6000;
    assert(partial.owner.next(yes,partial.status,6000,4,partial.ticket,partial.message));
    assert(partial.owner.acknowledge(yes,partial.ticket,6000,true));
    assert(!partial.owner.next(yes,partial.status,6000,2,partial.ticket,partial.message));
    assert(partial.owner.state()==ConnectionState::cleanup);
}
void dispatch_faults() {
    for(unsigned fault=0;fault<7;++fault) {
        Fixture f;
        MqttConfirmation confirmations(1);
        MqttEvents events(1);
        MqttDispatch dispatch(f.owner,confirmations,events);
        assert(!dispatch.next(yes,f.status,1000,f.ticket,f.message));
        assert(events.submit({1,MqttEventKind::connected,0}));
        assert(dispatch.pump(yes,1000)==DispatchResult::connected);
        if(fault==0) {
            assert(events.submit({1,MqttEventKind::connected,0}));
            assert(!dispatch.next(yes,f.status,1000,f.ticket,f.message));
        } else if(fault==1) {
            assert(events.submit({1,MqttEventKind::published,42}));
            assert(!dispatch.next(yes,f.status,1000,f.ticket,f.message));
        } else {
            assert(dispatch.next(yes,f.status,1000,f.ticket,f.message));
            if(fault==2) {
                assert(events.submit({1,MqttEventKind::published,42}));
                assert(dispatch.pump(yes,1000)==DispatchResult::waiting);
                assert(!dispatch.bind(yes,1000,-1));
            }
            if(fault==3) {
                assert(!events.submit({1,MqttEventKind::disconnected,0}));
                assert(!dispatch.bind(yes,1000,42));
            }
            if(fault==4) {
                assert(dispatch.bind(yes,1000,42));
                assert(events.submit({1,MqttEventKind::published,43}));
                assert(dispatch.pump(yes,1000)==DispatchResult::rejected);
            }
            if(fault==5) assert(dispatch.pump(yes,4000)==DispatchResult::rejected);
            if(fault==6) {
                assert(dispatch.bind(yes,1000,42));
                assert(!dispatch.bind(yes,1000,42));
            }
        }
        assert(f.owner.state()==ConnectionState::cleanup);
        assert(confirmations.rejected() && events.rejected());
        assert(!dispatch.next(yes,f.status,1000,f.ticket,f.message));
        assert(!f.ticket.ordinal && !f.message.topic[0]);
    }
    Fixture f;
    MqttConfirmation wrong(2);
    MqttEvents events(1);
    MqttDispatch dispatch(f.owner,wrong,events);
    assert(dispatch.pump(yes,1000)==DispatchResult::rejected);
    assert(f.owner.state()==ConnectionState::cleanup);
}
void planned_cleanup(Fixture& f) {
    start_online(f);
    assert(f.owner.next(yes,f.status,1000,1,f.ticket,f.message) && f.ack());
    assert(f.owner.offline_confirmed() && f.owner.state()==ConnectionState::cleanup);
}
void retirement_receipts() {
    Fixture f; planned_cleanup(f);
    MqttRetirement proof(f.owner);
    for(unsigned i=0;i<5;++i) {
        assert(!f.owner.reserve(yes,1000));
        assert(proof.observe(1,static_cast<RetirementStep>(i),true));
    }
    assert(proof.state()==RetirementState::complete);
    assert(f.owner.reserve(yes,1000) && f.owner.generation()==2);
    assert(!proof.observe(1,RetirementStep::destroyed,true));
    assert(f.owner.state()==ConnectionState::starting);
    Fixture uncertain; start_online(uncertain); uncertain.owner.disconnected();
    MqttRetirement no_offline(uncertain.owner);
    assert(!no_offline.observe(1,RetirementStep::stopped,true));
    assert(uncertain.owner.state()==ConnectionState::locked);
}
void retirement_receipt_failures() {
    for(unsigned step=0;step<5;++step) {
        Fixture f; planned_cleanup(f);
        MqttRetirement proof(f.owner);
        for(unsigned i=0;i<step;++i)
            assert(proof.observe(1,static_cast<RetirementStep>(i),true));
        assert(!proof.observe(1,static_cast<RetirementStep>(step),false));
        assert(proof.state()==RetirementState::rejected);
        assert(f.owner.state()==ConnectionState::locked && !f.owner.reserve(yes,1000));
    }
    for(unsigned fault=0;fault<3;++fault) {
        Fixture f; planned_cleanup(f);
        MqttRetirement proof(f.owner);
        if(fault==0) assert(!proof.observe(2,RetirementStep::stopped,true));
        if(fault==1) assert(!proof.observe(1,RetirementStep::outbox_empty,true));
        if(fault==2) proof.cancel();
        assert(f.owner.state()==ConnectionState::locked);
    }
}
}
int main() {
    reconnect(); admission(); failures(); periodic(); periodic_failures();
    retirement_receipts(); retirement_receipt_failures();
    dispatch_faults();
    retirement(); retirement_failures();
    HaQaWorkspace workspace{};
    assert(offline_ha_smoke(workspace));
    std::printf("HA shared target smoke: PASS (host workspace=%zu bytes)\n",sizeof(workspace));
    std::puts("HA connection owner: PASS (fresh generations, stale ACK, lost admission, confirmed retirement, cleanup lock, periodic batches, ID reserve and offline retirement)");
}
