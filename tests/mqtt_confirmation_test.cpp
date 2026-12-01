#include "mqtt_confirmation.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::ha;
namespace {
void ordered() {
    MqttConfirmation map(9);
    PublicationTicket out{};
    for(unsigned i=1;i<=MqttConfirmation::max_publications;++i) {
        const int id=static_cast<int>(i);
        assert(map.bind({9,i},id));
        assert(!map.exhausted());
        assert(map.remaining_ids()==65535-i);
        assert(map.confirm(9,id,out));
        assert(out.connection==9 && out.ordinal==i);
    }
    assert(map.exhausted() && !map.rejected());
    assert(!map.bind({9,65536},1));
    assert(map.rejected());
}
void invalid_bind() {
    for(int id:{-2,-1,0,65536}) {
        MqttConfirmation map(1);
        assert(!map.bind({1,1},id) && map.rejected());
    }
    MqttConfirmation zero(0);
    assert(!zero.bind({0,1},1));
    MqttConfirmation gap(1);
    assert(!gap.bind({1,2},1));
    MqttConfirmation wrong(1);
    assert(!wrong.bind({2,1},1));
    MqttConfirmation pending(1);
    assert(pending.bind({1,1},1));
    assert(!pending.bind({1,2},2));
}
void invalid_ack() {
    for(unsigned fault=0;fault<5;++fault) {
        MqttConfirmation map(9);
        PublicationTicket out{99,99};
        assert(map.bind({9,1},42));
        if(fault==0) assert(!map.confirm(8,42,out));
        if(fault==1) assert(!map.confirm(9,43,out));
        if(fault==2) assert(!map.confirm(9,0,out));
        if(fault==3) {
            assert(map.confirm(9,42,out));
            assert(!map.confirm(9,42,out));
        }
        if(fault==4) {
            map.cancel();
            assert(!map.confirm(9,42,out));
        }
        assert(!out.connection && !out.ordinal && map.rejected());
    }
    MqttConfirmation reused(9);
    PublicationTicket out{};
    assert(reused.bind({9,1},42) && reused.confirm(9,42,out));
    assert(!reused.bind({9,2},42));
    MqttConfirmation next(10);
    assert(next.bind({10,1},42));
    assert(!next.confirm(9,42,out));
}
void near_wrap() {
    MqttConfirmation map(3);
    PublicationTicket out{};
    assert(map.bind({3,1},65534) && map.confirm(3,65534,out));
    assert(map.remaining_ids()==1);
    assert(map.bind({3,2},65535) && map.confirm(3,65535,out));
    assert(map.exhausted() && !map.bind({3,3},1));
    MqttConfirmation gap(4);
    assert(gap.bind({4,1},100) && gap.confirm(4,100,out));
    assert(!gap.bind({4,2},102));
    MqttConfirmation backward(5);
    assert(backward.bind({5,1},100) && backward.confirm(5,100,out));
    assert(!backward.bind({5,2},99));
}
}
int main() {
    ordered(); invalid_bind(); invalid_ack(); near_wrap();
    std::printf("MQTT confirmation mapping: PASS (65535 incremental IDs, no wrap/reuse/gaps, generation, failure latch; %zu bytes)\n",
                sizeof(MqttConfirmation));
}
