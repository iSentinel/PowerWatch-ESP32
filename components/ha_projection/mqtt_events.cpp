#include "mqtt_events.hpp"

namespace powerwatch::ha {
bool MqttEvents::submit(MqttEvent event) {
    const bool valid=event.generation==generation_ &&
        ((event.kind==MqttEventKind::connected && !event.packet_id) ||
         (event.kind==MqttEventKind::published && event.packet_id>0 &&
          event.packet_id<=65535));
    if(rejected() || !valid) {
        cancel(); return false;
    }
    const auto head=head_.load(std::memory_order_relaxed);
    const auto next=(head+1)%slots;
    if(next==tail_.load(std::memory_order_acquire)) {
        cancel(); return false;
    }
    events_[head]=event;
    head_.store(next,std::memory_order_release);
    return !rejected();
}
EventRead MqttEvents::take(MqttEvent& out) {
    out={};
    if(rejected()) return EventRead::rejected;
    const auto tail=tail_.load(std::memory_order_relaxed);
    if(tail==head_.load(std::memory_order_acquire))
        return rejected()?EventRead::rejected:EventRead::empty;
    const auto event=events_[tail];
    tail_.store((tail+1)%slots,std::memory_order_release);
    if(rejected()) return EventRead::rejected;
    out=event;
    return EventRead::ready;
}
}
