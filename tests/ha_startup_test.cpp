#include "ha_startup.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace powerwatch::ha;
using namespace powerwatch::management;
namespace {
constexpr std::string_view id="1234567890abcdef";
struct Fixture {
    StartupTransaction tx;
    DeviceStatus status{};
    PublicationTicket ticket{};
    Message message{};
    Fixture() {
        status.network=true; status.uptime_ms=1000;
        status.voltage={2302,0,no_voltage};
        assert(tx.begin(id,9,1000));
    }
    bool next(std::uint64_t now=1000) {
        return tx.next(status,now,ticket,message);
    }
    bool ack(std::uint64_t now=1000) { return tx.acknowledge(ticket,now,true); }
    void reach_states() {
        for(unsigned i=0;i<4;++i) assert(next() && ack());
    }
};
void ordered() {
    Fixture f;
    for(unsigned i=0;i<startup_items;++i) {
        assert(f.tx.state()==StartupState::ready && f.next());
        assert(f.ticket.connection==9 && f.ticket.ordinal==i+1);
        assert(f.tx.state()==StartupState::pending);
        if(i==0) assert(std::string_view(f.message.payload.data())=="offline");
        if(i>=1 && i<=3) assert(f.message.retain);
        if(i==4) {
            assert(std::string_view(f.message.payload.data())=="230.2");
            f.status.voltage[1]=2310; // Later source changes do not tear the batch.
        }
        if(i==5) assert(std::string_view(f.message.payload.data())=="0.0");
        if(i==6) assert(std::string_view(f.message.payload.data())=="None");
        if(i>=4 && i<=6) assert(!f.message.retain);
        if(i==7) assert(std::string_view(f.message.payload.data())=="online");
        assert(f.ack());
    }
    assert(f.tx.state()==StartupState::complete);
    assert(!f.next() && !f.ticket.connection && !f.message.topic[0]);
}
void bad_ack() {
    for(unsigned fault=0;fault<5;++fault) {
        Fixture f;
        assert(f.next());
        auto ticket=f.ticket;
        if(fault==0) ++ticket.connection;
        if(fault==1) ++ticket.ordinal;
        if(fault==2) ticket.ordinal=0;
        const auto now=fault==3?4000:1000;
        assert(!f.tx.acknowledge(ticket,now,fault!=4));
        assert(f.tx.state()==StartupState::rejected);
        assert(!f.ack());
    }
    Fixture duplicate;
    assert(duplicate.next() && duplicate.ack());
    assert(!duplicate.ack());
    Fixture second;
    assert(second.next() && !second.next());
    assert(!second.ticket.connection && !second.message.topic[0]);
}
void expiry() {
    Fixture f;
    f.reach_states();
    assert(f.next() && f.ack());
    f.status.uptime_ms=2001;
    assert(!f.next(2001)); // Frozen sample cannot be refreshed mid-batch.
    Fixture offline;
    offline.reach_states();
    offline.status.network=false;
    assert(!offline.next());
    Fixture waiting;
    assert(waiting.next() && waiting.tx.poll(3999));
    assert(!waiting.tx.poll(4000));
    Fixture rollback;
    assert(rollback.next(1001));
    assert(!rollback.ack(1000));
    Fixture stopped;
    stopped.tx.cancel();
    assert(!stopped.next());
    Fixture total;
    assert(!total.tx.poll(21000));
}
void admission() {
    StartupTransaction zero;
    assert(!zero.begin(id,0,1000));
    StartupTransaction invalid;
    assert(!invalid.begin("bad",9,1000));
    Fixture duplicate;
    assert(!duplicate.tx.begin(id,10,1000));
}
}
int main() {
    ordered(); bad_ack(); expiry(); admission();
    std::puts("HA startup transaction: PASS (ordered ACK, coherent sample, stale, timeout, replay, cancellation)");
}
