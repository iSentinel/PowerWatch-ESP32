#include "status_snapshot.hpp"

namespace powerwatch::management {
bool StatusSnapshot::publish(const DeviceStatus& status) {
    Lease lease(flag_);
    if(!lease || locked_) return false;
    if(seen_ && status.uptime_ms<last_ms_) {
        visible_=false; locked_=true; return false;
    }
    if(seen_ && status.uptime_ms==last_ms_) return false;
    latest_=status;
    last_ms_=status.uptime_ms;
    seen_=true; visible_=true;
    return true;
}
bool StatusSnapshot::read(std::uint64_t now,DeviceStatus& out) {
    out={};
    Lease lease(flag_);
    if(!lease || locked_ || !visible_ || now<last_ms_ ||
       now-last_ms_>max_age_ms) return false;
    out=latest_;
    return true;
}
bool StatusSnapshot::invalidate() {
    Lease lease(flag_);
    if(!lease) return false;
    visible_=false;
    return true;
}
}
