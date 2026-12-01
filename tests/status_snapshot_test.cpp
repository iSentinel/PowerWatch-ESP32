#include "status_snapshot.hpp"
#include <cassert>
#include <cstdio>
#include <thread>
using namespace powerwatch::management;
namespace {
DeviceStatus fixture(std::uint64_t seq) {
    DeviceStatus s{};
    s.uptime_ms=seq; s.network=true;
    s.voltage={static_cast<std::uint16_t>(seq%4001),
               static_cast<std::uint16_t>(seq%4001),
               static_cast<std::uint16_t>(seq%4001)};
    s.resources.internal_free=static_cast<std::uint32_t>(seq);
    return s;
}
void lifecycle() {
    StatusSnapshot box;
    DeviceStatus out=fixture(99);
    assert(!box.read(0,out) && out.voltage[0]==no_voltage);
    assert(box.publish(fixture(10)));
    assert(box.read(10,out) && out.uptime_ms==10);
    assert(box.read(1010,out));
    assert(!box.read(1011,out) && !out.network);
    assert(!box.read(9,out));
    assert(!box.publish(fixture(10)));
    assert(box.invalidate());
    assert(!box.read(10,out));
    assert(!box.publish(fixture(10)));
    assert(box.publish(fixture(11)));
    assert(box.read(11,out));
    assert(!box.publish(fixture(9)));
    assert(!box.read(11,out) && !out.network);
    assert(!box.publish(fixture(12)));
}
void concurrent() {
    StatusSnapshot box;
    std::atomic_bool done{false};
    std::atomic<std::uint64_t> published{0};
    std::atomic<unsigned> reads{0};
    assert(box.publish(fixture(0)));
    auto reader=[&] {
        unsigned count=0;
        do {
            DeviceStatus s{};
            const auto now=published.load(std::memory_order_acquire);
            if(box.read(now,s)) {
                assert(s.uptime_ms<=now && now-s.uptime_ms<=1000);
                assert(s.voltage[0]==s.uptime_ms%4001);
                assert(s.voltage[0]==s.voltage[1] && s.voltage[1]==s.voltage[2]);
                assert(s.resources.internal_free==s.uptime_ms);
                ++count;
            }
        } while(!done.load(std::memory_order_acquire));
        reads.fetch_add(count);
    };
    std::thread a(reader),b(reader);
    for(std::uint64_t i=1;i<=20000;++i) {
        while(!box.publish(fixture(i))) std::this_thread::yield();
        published.store(i,std::memory_order_release);
        if(i%100==0) std::this_thread::yield();
    }
    done.store(true,std::memory_order_release);
    a.join(); b.join();
    DeviceStatus out{};
    assert(box.read(20000,out) && out.uptime_ms==20000);
    assert(reads.load()>0);
}
}
int main() {
    lifecycle(); concurrent();
    std::puts("Status snapshot: PASS (expiry, invalidation, rollback, 20000 cross-thread publications)");
}
