#include "mqtt_events.hpp"

namespace powerwatch::ha {
namespace {
#ifdef ESP_PLATFORM
class Guard {
public:
    explicit Guard(portMUX_TYPE& lock):lock_(lock) { portENTER_CRITICAL(&lock_); }
    ~Guard() { portEXIT_CRITICAL(&lock_); }
    Guard(const Guard&)=delete;
    Guard& operator=(const Guard&)=delete;
private:
    portMUX_TYPE& lock_;
};
#else
using Guard=std::lock_guard<std::mutex>;
#endif
}
void MqttEvents::cancel() {
    Guard guard(lock_);
    failed_=true;
}
bool MqttEvents::rejected() const {
    Guard guard(lock_);
    return !generation_ || failed_;
}
bool MqttEvents::submit(MqttEvent event) {
    Guard guard(lock_);
    const bool valid=generation_ && event.generation==generation_ &&
        ((event.kind==MqttEventKind::connected && !event.packet_id) ||
         (event.kind==MqttEventKind::published && event.packet_id>0 &&
          event.packet_id<=65535));
    const auto next=(head_+1)%slots;
    if(failed_ || !valid || next==tail_) {
        failed_=true; return false;
    }
    events_[head_]=event;
    head_=next;
    return true;
}
EventRead MqttEvents::take(MqttEvent& out) {
    Guard guard(lock_);
    out={};
    if(!generation_ || failed_) return EventRead::rejected;
    if(tail_==head_) return EventRead::empty;
    out=events_[tail_];
    tail_=(tail_+1)%slots;
    return EventRead::ready;
}
}
