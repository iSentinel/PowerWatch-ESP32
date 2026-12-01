#include "ha_startup.hpp"
#include <algorithm>

namespace powerwatch::ha {
bool StartupTransaction::reject() {
    cancel();
    return false;
}
bool StartupTransaction::begin(std::string_view id,std::uint64_t connection,
                               std::uint64_t now) {
    Message probe{};
    if(state_!=StartupState::fresh || !connection || !availability(id,false,probe))
        return reject();
    std::copy(id.begin(),id.end(),id_.begin());
    connection_=connection;
    start_=last_=now;
    state_=StartupState::ready;
    return true;
}
bool StartupTransaction::sample_fresh(std::uint64_t now) const {
    return sample_.network && now>=sample_.uptime_ms && now-sample_.uptime_ms<=1000;
}
bool StartupTransaction::time_ok(std::uint64_t now) {
    if(now<last_ || now-start_>=total_budget_ms) return reject();
    last_=now;
    if(state_==StartupState::pending && now-sent_>=ack_budget_ms)
        return reject();
    return true;
}
bool StartupTransaction::poll(std::uint64_t now) {
    if(state_!=StartupState::ready && state_!=StartupState::pending)
        return false;
    if(!time_ok(now)) return false;
    if((index_>4 || (index_==4 && state_==StartupState::pending)) &&
       !sample_fresh(now)) return reject();
    return true;
}
bool StartupTransaction::next(const management::DeviceStatus& status,std::uint64_t now,
                              PublicationTicket& ticket,Message& out) {
    ticket={}; out={};
    if(state_!=StartupState::ready || !poll(now)) return reject();
    if(index_==4) sample_=status;
    if(index_>=4 && (!status.network || now<status.uptime_ms ||
        now-status.uptime_ms>1000 || !sample_fresh(now))) return reject();
    if(!startup_message({id_.data(),id_.size()},static_cast<StartupItem>(index_),
                        index_>=4?sample_:status,now,out)) return reject();
    ticket={connection_,index_+1};
    sent_=now;
    state_=StartupState::pending;
    return true;
}
bool StartupTransaction::acknowledge(PublicationTicket ticket,std::uint64_t now,
                                     bool confirmed) {
    if(state_!=StartupState::pending || !poll(now) || !confirmed ||
       ticket.connection!=connection_ || ticket.ordinal!=index_+1)
        return reject();
    ++index_;
    state_=index_==startup_items?StartupState::complete:StartupState::ready;
    return true;
}
}
