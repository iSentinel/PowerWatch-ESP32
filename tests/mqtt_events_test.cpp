#include "mqtt_events.hpp"
#include <cassert>
#include <atomic>
#include <cstdio>
#include <thread>

using namespace powerwatch::ha;
namespace {
void boundaries() {
    MqttEvents queue(9);
    MqttEvent event{99,MqttEventKind::published,42};
    assert(queue.take(event)==EventRead::empty && !event.generation);
    assert(queue.submit({9,MqttEventKind::connected,0}));
    for(unsigned i=1;i<MqttEvents::capacity;++i)
        assert(queue.submit({9,MqttEventKind::published,static_cast<int>(i)}));
    assert(queue.take(event)==EventRead::ready &&
           event.kind==MqttEventKind::connected);
    assert(queue.submit({9,MqttEventKind::published,8}));
    for(int i=1;i<=8;++i) {
        assert(queue.take(event)==EventRead::ready);
        assert(event.generation==9 && event.kind==MqttEventKind::published &&
               event.packet_id==i);
    }
    assert(queue.take(event)==EventRead::empty && !event.generation);
    for(unsigned i=0;i<MqttEvents::capacity;++i)
        assert(queue.submit({9,MqttEventKind::published,1}));
    assert(!queue.submit({9,MqttEventKind::published,2}));
    assert(queue.take(event)==EventRead::rejected && !event.generation);
}
void faults() {
    for(auto event:{MqttEvent{8,MqttEventKind::published,1},
                    MqttEvent{9,MqttEventKind::published,0},
                    MqttEvent{9,MqttEventKind::published,65536},
                    MqttEvent{9,MqttEventKind::connected,1},
                    MqttEvent{9,MqttEventKind::disconnected,0},
                    MqttEvent{9,MqttEventKind::error,0},
                    MqttEvent{9,MqttEventKind::deleted,1},
                    MqttEvent{9,static_cast<MqttEventKind>(255),0}}) {
        MqttEvents queue(9);
        assert(queue.submit({9,MqttEventKind::published,42}));
        assert(!queue.submit(event) && queue.rejected());
        MqttEvent out{};
        assert(queue.take(out)==EventRead::rejected && !out.generation);
        assert(!queue.submit({9,MqttEventKind::published,43}));
    }
    MqttEvents zero(0);
    assert(!zero.submit({0,MqttEventKind::connected,0}));
    MqttEvents cancelled(9);
    cancelled.cancel();
    MqttEvent out{};
    assert(cancelled.take(out)==EventRead::rejected);
}
void cross_thread() {
    MqttEvents queue(9);
    constexpr unsigned count=10000;
    std::atomic<unsigned> consumed{0};
    std::thread producer([&] {
        for(unsigned i=1;i<=count;++i) {
            while(i-consumed.load()>MqttEvents::capacity)
                std::this_thread::yield();
            assert(queue.submit({9,MqttEventKind::published,static_cast<int>(i)}));
        }
    });
    for(unsigned i=1;i<=count;++i) {
        MqttEvent event{};
        EventRead result;
        do {
            result=queue.take(event);
            if(result==EventRead::empty) std::this_thread::yield();
        } while(result==EventRead::empty);
        assert(result==EventRead::ready && event.generation==9 &&
               event.packet_id==static_cast<int>(i));
        consumed.store(i);
    }
    producer.join();
    assert(!queue.rejected());
}
}
int main() {
    boundaries(); faults(); cross_thread();
    std::printf("MQTT event queue: PASS (capacity 8, fault latch, 10000 SPSC handoffs; %zu bytes)\n",
                sizeof(MqttEvents));
}
