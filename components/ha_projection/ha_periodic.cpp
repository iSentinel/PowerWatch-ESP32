#include "ha_periodic.hpp"
#include <algorithm>
#include <limits>

namespace powerwatch::ha {
bool PeriodicPublication::begin(std::string_view id,std::uint64_t generation,
                                std::uint64_t now) {
    Message probe{};
    if(rejected_ || generation_ || !generation || !availability(id,false,probe))
        return reject();
    std::copy(id.begin(),id.end(),id_.begin());
    generation_=generation;
    last_=finished_=now;
    return true;
}
bool PeriodicPublication::fresh(const management::DeviceStatus& status,
                                std::uint64_t now) {
    return status.network && now>=status.uptime_ms && now-status.uptime_ms<=1000;
}
bool PeriodicPublication::poll(std::uint64_t now) {
    if(rejected_ || offline_confirmed_ || !generation_ || now<last_) return reject();
    last_=now;
    if(offline_pending_ && now-offline_sent_>=StartupTransaction::ack_budget_ms)
        return reject();
    if(active_ && !fresh(sample_,now)) return reject();
    return true;
}
bool PeriodicPublication::next(const management::DeviceStatus& status,
    std::uint64_t now,unsigned remaining_ids,PublicationTicket& ticket,Message& out) {
    ticket={}; out={};
    if(!poll(now)) return false;
    if(pending_ || !remaining_ids || remaining_ids>65535) return reject();
    if(!active_ && remaining_ids<4) {
        if(ordinal_==std::numeric_limits<unsigned>::max() ||
           !availability({id_.data(),id_.size()},false,out)) return reject();
        ticket={generation_,++ordinal_};
        pending_=offline_pending_=true;
        offline_sent_=now;
        return true;
    }
    if(active_ && remaining_ids<4-phase_) return reject();
    if(!active_) {
        if(now-finished_<interval_ms) return false;
        if(ordinal_>std::numeric_limits<unsigned>::max()-3) return reject();
        sample_=status;
        phase_=0; active_=true;
    }
    if(!fresh(status,now) || !fresh(sample_,now) ||
       !voltage_state({id_.data(),id_.size()},phase_,sample_,now,out))
        return reject();
    ticket={generation_,++ordinal_};
    pending_=true;
    return true;
}
bool PeriodicPublication::acknowledge(PublicationTicket ticket,std::uint64_t now,
                                      bool confirmed) {
    if(!poll(now) || (!active_ && !offline_pending_) || !pending_ || !confirmed ||
       ticket.connection!=generation_ || ticket.ordinal!=ordinal_)
        return reject();
    pending_=false;
    if(offline_pending_) {
        offline_pending_=false;
        offline_confirmed_=true;
        return true;
    }
    if(++phase_==3) {
        sample_={};
        active_=false;
        finished_=now;
    }
    return true;
}
}
