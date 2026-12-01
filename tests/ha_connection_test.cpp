#include "ha_qa_smoke.hpp"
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
    bool next() { return owner.next(yes,status,1000,ticket,message); }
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
    assert(!f.owner.next(yes,f.status,5999,f.ticket,f.message));
    assert(f.owner.state()==ConnectionState::online);
    f.status.uptime_ms=6000;
    f.status.voltage={2302,0,no_voltage};
    const char* expected[]={"230.2","0.0","None"};
    for(unsigned i=0;i<3;++i) {
        assert(f.owner.next(yes,f.status,6000+i,f.ticket,f.message));
        assert(f.ticket.connection==1 && f.ticket.ordinal==9+i);
        assert(std::string_view(f.message.payload.data())==expected[i]);
        assert(!f.message.retain);
        assert(f.owner.acknowledge(yes,f.ticket,6000+i,true));
        f.status.voltage={2222,2222,2222};
    }
    assert(!f.owner.next(yes,f.status,11001,f.ticket,f.message));
    f.status.uptime_ms=11002;
    assert(f.owner.next(yes,f.status,11002,f.ticket,f.message));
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
            assert(!f.owner.next(yes,f.status,6000,f.ticket,f.message));
        } else {
            assert(f.owner.next(yes,f.status,6000,f.ticket,f.message));
            if(fault==1) assert(!f.owner.poll(yes,7001));
            if(fault==2) {
                f.ticket.ordinal=8;
                assert(!f.owner.acknowledge(yes,f.ticket,6000,true));
            }
            if(fault==3) assert(!f.owner.acknowledge(yes,f.ticket,5999,true));
            if(fault==4) assert(!f.owner.acknowledge(yes,f.ticket,6000,false));
            if(fault==5) assert(!f.owner.next(yes,f.status,6000,f.ticket,f.message));
        }
        assert(f.owner.state()==ConnectionState::cleanup);
        assert(f.owner.retired(true));
    }
}
}
int main() {
    reconnect(); admission(); failures(); periodic(); periodic_failures();
    HaQaWorkspace workspace{};
    assert(offline_ha_smoke(workspace));
    std::printf("HA shared target smoke: PASS (host workspace=%zu bytes)\n",sizeof(workspace));
    std::puts("HA connection owner: PASS (fresh generations, stale ACK, lost admission, confirmed retirement, cleanup lock, periodic batches)");
}
